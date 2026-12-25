package io.github.ja2stracciatella

import java.io.File

enum class Campaign { JAGGED_ALLIANCE_2, UNFINISHED_BUSINESS }

/**
 * The rules of the desktop (UB::ChooseStart, UB_Launcher) for the Android
 * launcher: which campaign the mods mean, how a choice changes them and
 * where the Unfinished Business data is.
 */
object UnfinishedBusiness {
    const val MOD_ID = "unfinished-business"
    private const val DEFAULT_DIR = "Data-UB"
    private const val MAPS_SLF = "maps.slf"

    fun campaignOf(mods: List<String>?): Campaign {
        return if (mods?.contains(MOD_ID) == true) {
            Campaign.UNFINISHED_BUSINESS
        } else {
            Campaign.JAGGED_ALLIANCE_2
        }
    }

    /**
     * Unfinished Business goes first (lowest priority, other mods can build
     * on it) unless it is already in the list; Jagged Alliance 2 removes
     * only it. The other mods keep their order.
     */
    fun modsFor(mods: List<String>?, campaign: Campaign): List<String> {
        val current = mods ?: emptyList()
        return when (campaign) {
            Campaign.UNFINISHED_BUSINESS ->
                if (campaignOf(current) == Campaign.UNFINISHED_BUSINESS) current else listOf(MOD_ID) + current
            Campaign.JAGGED_ALLIANCE_2 -> current.filter { it != MOD_ID }
        }
    }

    /**
     * unfinished_business_dir if set, otherwise Data-UB (any case) in the
     * game folder, like EngineOptions::unfinished_business_data_dir. Null
     * if that folder does not exist.
     */
    fun dataDir(gameDir: String?, ubDir: String?): File? {
        if (!ubDir.isNullOrEmpty()) {
            val dir = File(ubDir)
            return if (dir.isDirectory) dir else null
        }
        if (gameDir.isNullOrEmpty()) {
            return null
        }
        return File(gameDir).listFiles()?.firstOrNull { f ->
            f.isDirectory && f.name.equals(DEFAULT_DIR, true)
        }
    }

    fun hasMapsSlf(dir: File): Boolean {
        return dir.listFiles()?.any { f -> f.isFile && f.name.equals(MAPS_SLF, true) } == true
    }

    /** Like UB::ChooseStart: offer the choice where the game would ask or start UB. */
    fun showChoice(dataDirFound: Boolean, modInSettings: Boolean): Boolean {
        return dataDirFound || modInSettings
    }
}
