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

add_library(engraving_testutils STATIC
    ${CMAKE_CURRENT_LIST_DIR}/scorecomp.cpp
    ${CMAKE_CURRENT_LIST_DIR}/scorecomp.h
    ${CMAKE_CURRENT_LIST_DIR}/scorerw.cpp
    ${CMAKE_CURRENT_LIST_DIR}/scorerw.h
    ${CMAKE_CURRENT_LIST_DIR}/testutils.cpp
    ${CMAKE_CURRENT_LIST_DIR}/testutils.h
)

target_include_directories(engraving_testutils PUBLIC
    ${PROJECT_BINARY_DIR}
    ${PROJECT_SOURCE_DIR}/src
    ${MUSE_FRAMEWORK_PATH}
    ${MUSE_FRAMEWORK_PATH}/framework
    ${MUSE_FRAMEWORK_PATH}/framework/global
)

target_link_libraries(engraving_testutils PUBLIC
    gmock
    muse_global
    engraving
)
