find_package(Qt6 6.2 REQUIRED COMPONENTS Test)

# Qt Test はテストのクラスごとに main を持つので、実行ファイルも分ける
foreach(test GameWindowTest RankingDialogTest)
    add_executable(${test}
        ${test}.cpp
    )
    ngg_enable_clang_tidy(${test})

    target_include_directories(${test}
        PRIVATE
            ${PROJECT_SOURCE_DIR}/tests   # MockRandom.h / FakeScoreRepository.h を再利用する
    )

    target_link_libraries(${test}
        PRIVATE
            Qt6::Test
            ngg::gui
            ngg::warnings
    )

    add_test(NAME ${test} COMMAND ${test})

    # 画面のない環境（CI）でも動くように、描画先を offscreen にする
    set_tests_properties(${test} PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
endforeach()
