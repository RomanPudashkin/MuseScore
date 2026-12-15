# SPDX-License-Identifier: GPL-3.0-only
# MuseScore-Studio-CLA-applies
#
# MuseScore Studio
# Music Composition & Notation
#
# Copyright (C) 2026 MuseScore Limited and others
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License version 3 as
# published by the Free Software Foundation.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program.  If not, see <https://www.gnu.org/licenses/>.

add_library(notation_mocks STATIC
    ${CMAKE_CURRENT_LIST_DIR}/clipboardmock.cpp
    ${CMAKE_CURRENT_LIST_DIR}/clipboardmock.h
    ${CMAKE_CURRENT_LIST_DIR}/excerptnotationmock.cpp
    ${CMAKE_CURRENT_LIST_DIR}/excerptnotationmock.h
    ${CMAKE_CURRENT_LIST_DIR}/instrumentsrepositorymock.cpp
    ${CMAKE_CURRENT_LIST_DIR}/instrumentsrepositorymock.h
    ${CMAKE_CURRENT_LIST_DIR}/masternotationmock.cpp
    ${CMAKE_CURRENT_LIST_DIR}/masternotationmock.h
    ${CMAKE_CURRENT_LIST_DIR}/notationautomationmock.cpp
    ${CMAKE_CURRENT_LIST_DIR}/notationautomationmock.h
    ${CMAKE_CURRENT_LIST_DIR}/notationcommandscontrollermock.cpp
    ${CMAKE_CURRENT_LIST_DIR}/notationcommandscontrollermock.h
    ${CMAKE_CURRENT_LIST_DIR}/notationconfigurationmock.cpp
    ${CMAKE_CURRENT_LIST_DIR}/notationconfigurationmock.h
    ${CMAKE_CURRENT_LIST_DIR}/notationelementsmock.cpp
    ${CMAKE_CURRENT_LIST_DIR}/notationelementsmock.h
    ${CMAKE_CURRENT_LIST_DIR}/notationinteractionmock.cpp
    ${CMAKE_CURRENT_LIST_DIR}/notationinteractionmock.h
    ${CMAKE_CURRENT_LIST_DIR}/notationmock.cpp
    ${CMAKE_CURRENT_LIST_DIR}/notationmock.h
    ${CMAKE_CURRENT_LIST_DIR}/notationnoteinputmock.cpp
    ${CMAKE_CURRENT_LIST_DIR}/notationnoteinputmock.h
    ${CMAKE_CURRENT_LIST_DIR}/notationpaintingmock.cpp
    ${CMAKE_CURRENT_LIST_DIR}/notationpaintingmock.h
    ${CMAKE_CURRENT_LIST_DIR}/notationpartsmock.cpp
    ${CMAKE_CURRENT_LIST_DIR}/notationpartsmock.h
    ${CMAKE_CURRENT_LIST_DIR}/notationplaybackmock.cpp
    ${CMAKE_CURRENT_LIST_DIR}/notationplaybackmock.h
    ${CMAKE_CURRENT_LIST_DIR}/notationscenemock.cpp
    ${CMAKE_CURRENT_LIST_DIR}/notationscenemock.h
    ${CMAKE_CURRENT_LIST_DIR}/notationselectionmock.cpp
    ${CMAKE_CURRENT_LIST_DIR}/notationselectionmock.h
    ${CMAKE_CURRENT_LIST_DIR}/notationselectionrangemock.cpp
    ${CMAKE_CURRENT_LIST_DIR}/notationselectionrangemock.h
    ${CMAKE_CURRENT_LIST_DIR}/notationstylemock.cpp
    ${CMAKE_CURRENT_LIST_DIR}/notationstylemock.h
    ${CMAKE_CURRENT_LIST_DIR}/notationundostackmock.cpp
    ${CMAKE_CURRENT_LIST_DIR}/notationundostackmock.h
    ${CMAKE_CURRENT_LIST_DIR}/notationviewconfigurationmock.cpp
    ${CMAKE_CURRENT_LIST_DIR}/notationviewconfigurationmock.h
    ${CMAKE_CURRENT_LIST_DIR}/notationviewmock.cpp
    ${CMAKE_CURRENT_LIST_DIR}/notationviewmock.h
    ${CMAKE_CURRENT_LIST_DIR}/notationviewplaybackmock.cpp
    ${CMAKE_CURRENT_LIST_DIR}/notationviewplaybackmock.h
    ${CMAKE_CURRENT_LIST_DIR}/notationviewstatemock.cpp
    ${CMAKE_CURRENT_LIST_DIR}/notationviewstatemock.h
    ${CMAKE_CURRENT_LIST_DIR}/selectinstrumentsscenariomock.cpp
    ${CMAKE_CURRENT_LIST_DIR}/selectinstrumentsscenariomock.h
)

target_include_directories(notation_mocks PUBLIC
    ${PROJECT_BINARY_DIR}
    ${PROJECT_SOURCE_DIR}/src
    ${MUSE_FRAMEWORK_PATH}
    ${MUSE_FRAMEWORK_PATH}/framework
    ${MUSE_FRAMEWORK_PATH}/framework/global
)

target_link_libraries(notation_mocks PUBLIC
    gmock
    muse_global
    notation
)
