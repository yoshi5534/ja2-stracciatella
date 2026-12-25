package io.github.ja2stracciatella

import kotlinx.serialization.decodeFromString
import kotlinx.serialization.json.Json
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.JsonPrimitive
import kotlinx.serialization.json.jsonObject
import org.junit.Assert.assertEquals
import org.junit.Test

class Ja2JsonFileTest {
    private val format = Json { prettyPrint = true }

    private fun merged(existing: String?, known: Ja2Json): JsonObject {
        return Json.parseToJsonElement(Ja2JsonFile.merge(existing, known, format)).jsonObject
    }

    @Test
    fun keepsUnknownKeys() {
        val existing = """{"mods":["x"],"unfinished_business_dir":"/ub","brightness":-1.0}"""
        val result = merged(existing, Ja2Json(vanillaGameDir = "/g"))
        assertEquals(setOf("mods", "unfinished_business_dir", "brightness", "game_dir"), result.keys)
        assertEquals(JsonPrimitive("/g"), result["game_dir"])
        assertEquals("""["x"]""", result["mods"].toString())
        assertEquals(JsonPrimitive("/ub"), result["unfinished_business_dir"])
        assertEquals(JsonPrimitive(-1.0), result["brightness"])
    }

    @Test
    fun replacesKnownKeys() {
        val existing = """{"game_dir":"/old","debug":true,"save_game_dir":"/saves"}"""
        val result = merged(existing, Ja2Json(vanillaGameDir = "/new", debug = false))
        assertEquals(setOf("game_dir", "debug", "save_game_dir"), result.keys)
        assertEquals(JsonPrimitive("/new"), result["game_dir"])
        assertEquals(JsonPrimitive(false), result["debug"])
        assertEquals(JsonPrimitive("/saves"), result["save_game_dir"])
    }

    @Test
    fun formatReadsAFileWithUnknownKeys() {
        val text = Ja2JsonFile.merge(
            """{"mods":["x"],"brightness":-1.0,"fullscreen":false}""",
            Ja2Json(vanillaGameDir = "/g", debug = true),
            Ja2JsonFile.format
        )
        val json: Ja2Json = Ja2JsonFile.format.decodeFromString(text)
        assertEquals("/g", json.vanillaGameDir)
        assertEquals(true, json.debug)
    }

    @Test
    fun keepsUnknownKeysOfAFileWithComments() {
        // Like the template the game writes (ja2_json.rs ensure_existence)
        val existing = """
            {
              // Put the directory to your original ja2 installation into the line below.
              "game_dir": "/old",
              /* several
                 lines */ "fullscreen": false,
              # hash comment
              "url": "http://example.org/a#b//c"
            }
        """.trimIndent()
        val result = merged(existing, Ja2Json(vanillaGameDir = "/g"))
        assertEquals(setOf("game_dir", "fullscreen", "url"), result.keys)
        assertEquals(JsonPrimitive("/g"), result["game_dir"])
        assertEquals(JsonPrimitive(false), result["fullscreen"])
        assertEquals(JsonPrimitive("http://example.org/a#b//c"), result["url"])
    }

    @Test
    fun decodeAcceptsComments() {
        val text = "{\n  // comment\n  \"game_dir\": \"/g\\\\x\", # \"debug\": false\n  \"debug\": true\n}"
        val json = Ja2JsonFile.decode(text, Ja2JsonFile.format)
        assertEquals("/g\\x", json.vanillaGameDir)
        assertEquals(true, json.debug)
    }

    @Test
    fun nullKeepsTheExistingValue() {
        val result = merged("""{"save_game_dir":"/saves"}""", Ja2Json(saveGameDir = null))
        assertEquals(JsonPrimitive("/saves"), result["save_game_dir"])
    }

    @Test
    fun emptyUnfinishedBusinessDirReplacesAFolder() {
        // "Use Data-UB" writes "", which the game reads as not set
        val existing = """{"game_dir":"/g","unfinished_business_dir":"/old/ub","mods":["unfinished-business"]}"""
        val result = merged(existing, Ja2Json(unfinishedBusinessDir = ""))
        assertEquals(setOf("game_dir", "unfinished_business_dir", "mods"), result.keys)
        assertEquals(JsonPrimitive(""), result["unfinished_business_dir"])
        assertEquals(JsonPrimitive("/g"), result["game_dir"])
    }

    @Test
    fun invalidExistingIsIgnored() {
        val known = Ja2Json(vanillaGameDir = "/g", resolution = Resolution(800u, 600u))
        for (existing in listOf("nicht json", null, "[1, 2]")) {
            val result = merged(existing, known)
            assertEquals(setOf("game_dir", "res"), result.keys)
            assertEquals(JsonPrimitive("800x600"), result["res"])
        }
    }
}
