cmake_minimum_required(VERSION 3.16)

project(Budgy VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Turn this OFF (cmake -DBUDGY_BUILD_GUI=OFF) to build only the console
# program and tests, for example on a computer without Qt installed.
option(BUDGY_BUILD_GUI "Build the Qt Quick app" ON)

# ---------------------------------------------------------------------------
# 1. budgy_core: the CIS 25 classes. No Qt here, only standard C++.
# ---------------------------------------------------------------------------
add_library(budgy_core STATIC
    src/core/Transaction.h      src/core/Transaction.cpp
    src/core/Budget.h           src/core/Budget.cpp
    src/core/BudgetManager.h    src/core/BudgetManager.cpp
    src/core/AlertSystem.h      src/core/AlertSystem.cpp
    src/core/FileStorage.h      src/core/FileStorage.cpp
    src/core/Validation.h       src/core/Validation.cpp
    src/core/SixMonthProjection.h src/core/SixMonthProjection.cpp
)
target_include_directories(budgy_core PUBLIC src/core)

# ---------------------------------------------------------------------------
# 2. budgy_console: the original menu-based program.
# ---------------------------------------------------------------------------
add_executable(budgy_console src/console/main.cpp)
target_link_libraries(budgy_console PRIVATE budgy_core)

# ---------------------------------------------------------------------------
# 3. budgy_core_tests: quick checks of the business rules (run with ctest).
# ---------------------------------------------------------------------------
enable_testing()
add_executable(budgy_core_tests tests/core_tests.cpp)
target_link_libraries(budgy_core_tests PRIVATE budgy_core)
add_test(NAME budgy_core_tests COMMAND budgy_core_tests)

# ---------------------------------------------------------------------------
# 4. budgy_app: the Qt Quick (QML) app for phones and desktop.
# ---------------------------------------------------------------------------
if(BUDGY_BUILD_GUI)
    find_package(Qt6 6.4 COMPONENTS Quick QuickControls2)

    if(NOT Qt6_FOUND)
        message(WARNING
            "Qt 6 was not found, so only the console program will be built. "
            "Install Qt 6 or set CMAKE_PREFIX_PATH to your Qt folder.")
    else()
        qt_standard_project_setup()

        qt_add_executable(budgy_app
            src/app/main.cpp
            src/app/BudgyController.h
            src/app/BudgyController.cpp
        )

        # Theme.qml is a "singleton": one shared object holding colours and sizes.
        set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

        # Compiles the QML files into the program so it does not need loose
        # files next to it. They are loaded from qrc:/Budgy/qml/...
        qt_add_qml_module(budgy_app
            URI Budgy
            VERSION 1.0
            QML_FILES
                qml/Main.qml
                qml/Theme.qml
                qml/SetupPage.qml
                qml/DashboardPage.qml
                qml/TransactionsPage.qml
                qml/AddTransactionPage.qml
                qml/BudgetsPage.qml
                qml/SettingsPage.qml
                qml/components/AppIcon.qml
                qml/components/Card.qml
                qml/components/NavButton.qml
                qml/components/TransactionRow.qml
                qml/components/BudgetCard.qml
                qml/components/StatusBadge.qml
                qml/components/PageHeader.qml
                qml/components/BudgetDialog.qml
                qml/components/PrimaryButton.qml
                qml/components/FormField.qml
                qml/components/PageScroll.qml
        )

        target_link_libraries(budgy_app PRIVATE budgy_core Qt6::Quick Qt6::QuickControls2)

        set_target_properties(budgy_app PROPERTIES
            WIN32_EXECUTABLE TRUE
            MACOSX_BUNDLE TRUE
            MACOSX_BUNDLE_GUI_IDENTIFIER "edu.cis25.budgy"
            MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
            MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
            # Android: used by Qt's androiddeployqt when building an APK.
            # (PACKAGE_NAME and APP_NAME need Qt 6.8+; older Qt ignores them.)
            QT_ANDROID_PACKAGE_NAME "edu.cis25.budgy"
            QT_ANDROID_APP_NAME "Budgy"
            QT_ANDROID_VERSION_NAME ${PROJECT_VERSION}
            QT_ANDROID_VERSION_CODE 1
        )

        install(TARGETS budgy_app
            BUNDLE DESTINATION .
            RUNTIME DESTINATION bin
        )
    endif()
endif()
