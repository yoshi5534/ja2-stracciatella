package io.github.ja2stracciatella

import java.io.File

enum class Campaign { JAGGED_ALLIANCE_2, UNFINISHED_BUSINESS }

// RED stub: signatures only, replaced by the real rules in the next commit
object UnfinishedBusiness {
    const val MOD_ID = "unfinished-business"

    fun campaignOf(mods: List<String>?): Campaign = Campaign.JAGGED_ALLIANCE_2

    fun modsFor(mods: List<String>?, campaign: Campaign): List<String> = mods ?: emptyList()

    fun dataDir(gameDir: String?, ubDir: String?): File? = null

    fun hasMapsSlf(dir: File): Boolean = false

    fun showChoice(dataDirFound: Boolean, modInSettings: Boolean): Boolean = false
}
