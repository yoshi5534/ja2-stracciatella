package io.github.ja2stracciatella

import kotlinx.serialization.SerializationException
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

    fun merge(existing: String?, known: Ja2Json, format: Json): String {
        val base = parseObject(existing, format)
        val knownKeys = format.encodeToJsonElement(known).jsonObject.filterValues { it !is JsonNull }
        return format.encodeToString(JsonObject(base + knownKeys))
    }

    private fun parseObject(text: String?, format: Json): Map<String, JsonElement> {
        if (text == null) {
            return emptyMap()
        }
        return try {
            format.parseToJsonElement(text) as? JsonObject ?: emptyMap()
        } catch (e: SerializationException) {
            emptyMap()
        }
    }
}
