cmake_minimum_required(VERSION 3.20)
project(XO-board-game-suite)

set(CMAKE_CXX_STANDARD 20)

# ---------------------------------------------------------------------------
#  The game files (UNCHANGED). Shared by the console app and the GUI app.
# ---------------------------------------------------------------------------
set(GAME_SOURCES
        Numerical_Tic-Tac-Toe.h
        Numerical_Tic-Tac-Toe.cpp
        MemoryBoard.h
        MemoryBoard.cpp
        _5x5_Tic_Tac_Toe.cpp
        _5x5_Tic_Tac_Toe.h
        wordTic_Tac_toe.cpp
        wordTic_Tac_toe.h
        infinity_Tic_Tac_Toe.cpp
        infinity_Tic_Tac_Toe.h
        SUS_Game.cpp
        SUS_Game.h
        Diamond_Tic-Tac-Toe.h
        Diamond_Tic-Tac-Toe.cpp
        Misere_Tic-Tac-Toe.cpp
        Misere_Tic-Tac-Toe.h
        FourInARowBoard.h
        FourInARowBoard.cpp
        four_by_four.h
        four_by_four.cpp
        Pyramid_xo.h
        Pyramid_xo.cpp
)

# ---------------------------------------------------------------------------
#  1) Console version (as before)
# ---------------------------------------------------------------------------
add_executable(OOP_a3_test main.cpp BoardGame_Framework.h ${GAME_SOURCES})

# ---------------------------------------------------------------------------
#  2) Windows GUI version  ->  FCAI_Arcade.exe
# ---------------------------------------------------------------------------
add_executable(FCAI_Arcade WIN32
        Gui_Main.cpp
        Gui_GameWindow.cpp
        Gui_GameWindow.h
        Gui_Theme.h
        Gui_Adapter.h
        Gui_EngineAdapter.h
        Gui_Numerical.cpp
        Gui_Memory.cpp
        Gui_5x5.cpp
        Gui_Word.cpp
        Gui_Infinity.cpp
        Gui_SUS.cpp
        Gui_Diamond.cpp
        Gui_Misere.cpp
        Gui_FourInARow.cpp
        Gui_FourByFour.cpp
        Gui_Pyramid.cpp
        BoardGame_Framework.h
        ${GAME_SOURCES}
)
target_link_libraries(FCAI_Arcade PRIVATE gdi32 user32)

# MinGW: link the runtime statically so the .exe runs on any PC without extra DLLs
if (MINGW)
    target_link_options(FCAI_Arcade PRIVATE -static -static-libgcc -static-libstdc++)
endif ()

# Copy the pixel font and the dictionary next to the .exe after every build
foreach (asset PressStart2P-Regular.ttf dic.txt)
    if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${asset}")
        add_custom_command(TARGET FCAI_Arcade POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/${asset}" "$<TARGET_FILE_DIR:FCAI_Arcade>")
    endif ()
endforeach ()
