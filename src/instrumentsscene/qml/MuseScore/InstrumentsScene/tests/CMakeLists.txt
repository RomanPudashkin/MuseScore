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

set(MODULE_TEST instrumentsscene_qml_tests)

set(MODULE_TEST_SRC
    ${CMAKE_CURRENT_LIST_DIR}/environment.cpp
    ${CMAKE_CURRENT_LIST_DIR}/layoutpaneltestutils.h
    ${CMAKE_CURRENT_LIST_DIR}/roottreeitem_tests.cpp
    ${CMAKE_CURRENT_LIST_DIR}/parttreeitem_tests.cpp
    ${CMAKE_CURRENT_LIST_DIR}/sharedparttreeitem_tests.cpp
    ${CMAKE_CURRENT_LIST_DIR}/stafftreeitem_tests.cpp
    ${CMAKE_CURRENT_LIST_DIR}/staffcontroltreeitem_tests.cpp
    ${CMAKE_CURRENT_LIST_DIR}/systemobjectslayertreeitem_tests.cpp
    ${CMAKE_CURRENT_LIST_DIR}/layoutpaneltreemodel/layoutpaneltreemodeltests.cpp
    ${CMAKE_CURRENT_LIST_DIR}/layoutpaneltreemodel/layoutpaneltreemodeltests.h
    ${CMAKE_CURRENT_LIST_DIR}/layoutpaneltreemodel/layoutpaneltreemodel_tests.cpp
    ${CMAKE_CURRENT_LIST_DIR}/layoutpaneltreemodel/layoutpaneltreemodel_move_tests.cpp
    ${CMAKE_CURRENT_LIST_DIR}/layoutpaneltreemodel/layoutpaneltreemodel_remove_tests.cpp
    ${CMAKE_CURRENT_LIST_DIR}/layoutpaneltreemodel/layoutpaneltreemodel_contextmenu_tests.cpp
    ${CMAKE_CURRENT_LIST_DIR}/layoutpaneltreemodel/layoutpaneltreemodel_selection_tests.cpp
    ${CMAKE_CURRENT_LIST_DIR}/layoutpanelcontextmenumodel_tests.cpp
    ${CMAKE_CURRENT_LIST_DIR}/instrumentsonscorelistmodel_tests.cpp
    ${CMAKE_CURRENT_LIST_DIR}/instrumentlistmodel_tests.cpp
)

set(MODULE_TEST_LINK
    engraving
    instrumentsscene
    instrumentsscene_qml
    notation_mocks
    project_mocks
)

include(SetupGTest)
