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

add_library(project_mocks STATIC
    ${CMAKE_CURRENT_LIST_DIR}/notationprojectmock.cpp
    ${CMAKE_CURRENT_LIST_DIR}/notationprojectmock.h
    ${CMAKE_CURRENT_LIST_DIR}/projectconfigurationmock.cpp
    ${CMAKE_CURRENT_LIST_DIR}/projectconfigurationmock.h
    ${CMAKE_CURRENT_LIST_DIR}/projectsessionmock.cpp
    ${CMAKE_CURRENT_LIST_DIR}/projectsessionmock.h
)

target_include_directories(project_mocks PUBLIC
    ${PROJECT_BINARY_DIR}
    ${PROJECT_SOURCE_DIR}/src
    ${MUSE_FRAMEWORK_PATH}
    ${MUSE_FRAMEWORK_PATH}/framework
    ${MUSE_FRAMEWORK_PATH}/framework/global
)

target_link_libraries(project_mocks PUBLIC
    gmock
    muse_global
    project
)
