package io.github.ja2stracciatella

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import java.io.File

class UnfinishedBusinessTest {
    @get:Rule
    val temp = TemporaryFolder()

    @Test
    fun campaignOfEmpty() {
        assertEquals(Campaign.JAGGED_ALLIANCE_2, UnfinishedBusiness.campaignOf(null))
        assertEquals(Campaign.JAGGED_ALLIANCE_2, UnfinishedBusiness.campaignOf(emptyList()))
        assertEquals(Campaign.JAGGED_ALLIANCE_2, UnfinishedBusiness.campaignOf(listOf("a")))
        assertEquals(
            Campaign.UNFINISHED_BUSINESS,
            UnfinishedBusiness.campaignOf(listOf("a", "unfinished-business"))
        )
    }

    @Test
    fun modIdIgnoresCase() {
        assertEquals(
            Campaign.UNFINISHED_BUSINESS,
            UnfinishedBusiness.campaignOf(listOf("Unfinished-Business"))
        )
        val mods = listOf("Unfinished-Business", "a")
        assertEquals(mods, UnfinishedBusiness.modsFor(mods, Campaign.UNFINISHED_BUSINESS))
        assertEquals(listOf("a"), UnfinishedBusiness.modsFor(mods, Campaign.JAGGED_ALLIANCE_2))
    }

    @Test
    fun modsForAddsUbFirst() {
        assertEquals(
            listOf("unfinished-business", "a"),
            UnfinishedBusiness.modsFor(listOf("a"), Campaign.UNFINISHED_BUSINESS)
        )
        assertEquals(
            listOf("unfinished-business"),
            UnfinishedBusiness.modsFor(null, Campaign.UNFINISHED_BUSINESS)
        )
    }

    @Test
    fun modsForNoDuplicate() {
        val mods = listOf("a", "unfinished-business", "b")
        assertEquals(mods, UnfinishedBusiness.modsFor(mods, Campaign.UNFINISHED_BUSINESS))
    }

    @Test
    fun modsForKeepsOtherMods() {
        assertEquals(
            listOf("a", "b"),
            UnfinishedBusiness.modsFor(
                listOf("unfinished-business", "a", "b"),
                Campaign.JAGGED_ALLIANCE_2
            )
        )
        assertEquals(
            listOf("a", "b"),
            UnfinishedBusiness.modsFor(
                listOf("a", "unfinished-business", "b", "unfinished-business"),
                Campaign.JAGGED_ALLIANCE_2
            )
        )
        assertEquals(emptyList<String>(), UnfinishedBusiness.modsFor(null, Campaign.JAGGED_ALLIANCE_2))
    }

    @Test
    fun dataDirOptionWins() {
        val gameDir = temp.newFolder("game")
        temp.newFolder("game", "Data-UB")
        val ubDir = temp.newFolder("ub")
        assertEquals(ubDir, UnfinishedBusiness.dataDir(gameDir.path, ubDir.path))
    }

    @Test
    fun dataDirFindsDataUbIgnoringCase() {
        val gameDir = temp.newFolder("game")
        val dataUb = temp.newFolder("game", "data-ub")
        assertEquals(dataUb, UnfinishedBusiness.dataDir(gameDir.path, null))
        assertEquals(dataUb, UnfinishedBusiness.dataDir(gameDir.path, ""))
    }

    @Test
    fun dataDirMissing() {
        val gameDir = temp.newFolder("game")
        temp.newFile("game/Data-UB")
        assertNull(UnfinishedBusiness.dataDir(gameDir.path, null))
        assertNull(UnfinishedBusiness.dataDir(null, null))
        assertNull(UnfinishedBusiness.dataDir(File(gameDir, "missing").path, null))
    }

    @Test
    fun dataDirOptionThatIsNoFolderIsMissing() {
        // Like the game: a set unfinished_business_dir is used even when it
        // is gone, Data-UB next to Data does not stand in for it
        val gameDir = temp.newFolder("game")
        temp.newFolder("game", "Data-UB")
        assertNull(UnfinishedBusiness.dataDir(gameDir.path, File(gameDir, "missing").path))
    }

    @Test
    fun checkedDirNamesTheFolder() {
        val gameDir = temp.newFolder("game")
        assertEquals("/ub", UnfinishedBusiness.checkedDir(gameDir.path, "/ub"))
        assertEquals(File(gameDir, "Data-UB").path, UnfinishedBusiness.checkedDir(gameDir.path, null))
        val dataUb = temp.newFolder("game", "data-ub")
        assertEquals(dataUb.path, UnfinishedBusiness.checkedDir(gameDir.path, ""))
    }

    @Test
    fun hasMapsSlfIgnoresCase() {
        val dir = temp.newFolder("ub")
        assertFalse(UnfinishedBusiness.hasMapsSlf(dir))
        temp.newFile("ub/Maps.slf")
        assertTrue(UnfinishedBusiness.hasMapsSlf(dir))
        assertFalse(UnfinishedBusiness.hasMapsSlf(File(dir, "missing")))
    }

    @Test
    fun showChoiceTable() {
        assertFalse(UnfinishedBusiness.showChoice(dataDirFound = false, modInSettings = false))
        assertTrue(UnfinishedBusiness.showChoice(dataDirFound = true, modInSettings = false))
        assertTrue(UnfinishedBusiness.showChoice(dataDirFound = false, modInSettings = true))
        assertTrue(UnfinishedBusiness.showChoice(dataDirFound = true, modInSettings = true))
    }

    @Test
    fun showChoiceWhileUbIsChosen() {
        // No data folder and no mod in ja2.json at load, but chosen since
        assertTrue(UnfinishedBusiness.showChoice(false, false, Campaign.UNFINISHED_BUSINESS))
        assertFalse(UnfinishedBusiness.showChoice(false, false, Campaign.JAGGED_ALLIANCE_2))
        assertTrue(UnfinishedBusiness.showChoice(true, false, Campaign.JAGGED_ALLIANCE_2))
        assertTrue(UnfinishedBusiness.showChoice(false, true, Campaign.JAGGED_ALLIANCE_2))
    }
}
