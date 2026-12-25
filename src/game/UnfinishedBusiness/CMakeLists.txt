file(GLOB LOCAL_JA2_HEADERS ${CMAKE_CURRENT_SOURCE_DIR}/*.h)

set(LOCAL_JA2_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/UB_Campaign.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/UB_Companions.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/UB_Dealers.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/UB_Dialogue.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/UB_EndGame.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/UB_EnemyStrength.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/UB_GameStart.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/UB_JerryMap.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/UB_Laptop.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/UB_Launcher.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/UB_MainQuest.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/UB_Mercs.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/UB_Morris.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/UB_QuestMails.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/UB_Quotes.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/UB_Rules.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/UB_Startup.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/UB_StrategicAI.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/UB_World.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/UnfinishedBusiness.cc
)

if (IOS)
    # The remembered choice JA2/UB in the app's preferences (CoreFoundation)
    set(LOCAL_JA2_SOURCES
        ${LOCAL_JA2_SOURCES}
        ${CMAKE_CURRENT_SOURCE_DIR}/UB_Startup_ios.cc
    )
endif()

if (WITH_UNITTESTS)
    set(LOCAL_JA2_SOURCES
        ${LOCAL_JA2_SOURCES}
        ${CMAKE_CURRENT_SOURCE_DIR}/UB_Campaign_unittest.cc
        ${CMAKE_CURRENT_SOURCE_DIR}/UB_Companions_unittest.cc
        ${CMAKE_CURRENT_SOURCE_DIR}/UB_EndGame_unittest.cc
        ${CMAKE_CURRENT_SOURCE_DIR}/UB_EnemyStrength_unittest.cc
        ${CMAKE_CURRENT_SOURCE_DIR}/UB_GameStart_unittest.cc
        ${CMAKE_CURRENT_SOURCE_DIR}/UB_JerryMap_unittest.cc
        ${CMAKE_CURRENT_SOURCE_DIR}/UB_Launcher_unittest.cc
        ${CMAKE_CURRENT_SOURCE_DIR}/UB_MainQuest_unittest.cc
        ${CMAKE_CURRENT_SOURCE_DIR}/UB_Mercs_unittest.cc
        ${CMAKE_CURRENT_SOURCE_DIR}/UB_Morris_unittest.cc
        ${CMAKE_CURRENT_SOURCE_DIR}/UB_QuestMails_unittest.cc
        ${CMAKE_CURRENT_SOURCE_DIR}/UB_Quotes_unittest.cc
        ${CMAKE_CURRENT_SOURCE_DIR}/UB_Rules_unittest.cc
        ${CMAKE_CURRENT_SOURCE_DIR}/UB_Startup_unittest.cc
        ${CMAKE_CURRENT_SOURCE_DIR}/UB_StrategicAI_unittest.cc
        ${CMAKE_CURRENT_SOURCE_DIR}/UB_World_unittest.cc
        ${CMAKE_CURRENT_SOURCE_DIR}/UnfinishedBusiness_unittest.cc
    )
endif()

set(JA2_SOURCES
    ${JA2_SOURCES}
    ${LOCAL_JA2_SOURCES}
    ${LOCAL_JA2_HEADERS}
    PARENT_SCOPE
)
