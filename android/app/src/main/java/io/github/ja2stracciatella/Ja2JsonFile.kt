package io.github.ja2stracciatella

import kotlinx.serialization.SerializationException
import kotlinx.serialization.decodeFromString
import kotlinx.serialization.encodeToString
import kotlinx.serialization.json.Json
import kotlinx.serialization.json.JsonElement
import kotlinx.serialization.json.JsonNull
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.encodeToJsonElement
import kotlinx.serialization.json.jsonObject

/**
 * Writes the settings the launcher knows into an existing ja2.json without
 * dropping the keys it does not know (mods, brightness, fullscreen, ...),
 * which the game or the desktop launcher may have written.
 */
object Ja2JsonFile {
    // ignoreUnknownKeys: the keys merge keeps must not make the next load fail
    val format = Json {
        prettyPrint = true
        ignoreUnknownKeys = true
    }

    /**
     * Keys that are null in [known] keep their value from [existing]: the
     * launcher cannot remove a key this way. Comments in [existing] are
     * accepted (the game accepts them too) but not written back.
     */
    fun merge(existing: String?, known: Ja2Json, format: Json): String {
        val base = parseObject(existing, format)
        val knownKeys = format.encodeToJsonElement(known).jsonObject.filterValues { it !is JsonNull }
        return format.encodeToString(JsonObject(base + knownKeys))
    }

    /** Reads the settings the launcher knows; comments are allowed. */
    fun decode(text: String, format: Json): Ja2Json {
        return format.decodeFromString(stripComments(text))
    }

    /**
     * Replaces comments outside of strings with spaces, like the
     * json_comments crate the game reads ja2.json with: `//` and `#` to the
     * end of the line, and `/* ... */`. Line breaks stay, so positions in
     * error messages keep their line.
     */
    fun stripComments(text: String): String {
        val out = StringBuilder(text.length)
        var i = 0
        var inString = false
        while (i < text.length) {
            val c = text[i]
            val next = if (i + 1 < text.length) text[i + 1] else '\u0000'
            if (inString) {
                out.append(c)
                if (c == '\\' && i + 1 < text.length) {
                    out.append(next)
                    i += 2
                    continue
                }
                if (c == '"') {
                    inString = false
                }
                i++
            } else if (c == '"') {
                inString = true
                out.append(c)
                i++
            } else if (c == '#' || (c == '/' && next == '/')) {
                while (i < text.length && text[i] != '\n') {
                    out.append(' ')
                    i++
                }
            } else if (c == '/' && next == '*') {
                val end = text.indexOf("*/", i + 2)
                val stop = if (end < 0) text.length else end + 2
                while (i < stop) {
                    out.append(if (text[i] == '\n') '\n' else ' ')
                    i++
                }
            } else {
                out.append(c)
                i++
            }
        }
        return out.toString()
    }

    private fun parseObject(text: String?, format: Json): Map<String, JsonElement> {
        if (text == null) {
            return emptyMap()
        }
        return try {
            format.parseToJsonElement(stripComments(text)) as? JsonObject ?: emptyMap()
        } catch (e: SerializationException) {
            emptyMap()
        }
    }
}
