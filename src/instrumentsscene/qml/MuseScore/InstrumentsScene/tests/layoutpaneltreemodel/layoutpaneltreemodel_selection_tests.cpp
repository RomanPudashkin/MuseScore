/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited and others
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "layoutpaneltreemodeltests.h"

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, SelectRow_MarksItemsSelected)
{
    // [GIVEN] Two instruments
    addPart(u"Flute");
    addPart(u"Oboe");
    createModel(); // Markings (Flute), Flute, Oboe

    // [WHEN] Flute is selected
    m_model->selectRow(row(1));

    // [THEN] Flute's row is selected
    EXPECT_TRUE(item(1)->isSelected());
    EXPECT_FALSE(item(2)->isSelected());

    // [WHEN] Oboe is selected
    m_model->selectRow(row(2));

    // [THEN] Only Oboe's row is selected
    EXPECT_FALSE(item(1)->isSelected());
    EXPECT_TRUE(item(2)->isSelected());

    // [WHEN] The selection is cleared
    m_model->clearSelection();

    // [THEN] Nothing is selected, and nothing can be moved or removed
    EXPECT_FALSE(item(2)->isSelected());
    EXPECT_FALSE(m_model->isMovingUpAvailable());
    EXPECT_FALSE(m_model->isMovingDownAvailable());
    EXPECT_FALSE(m_model->isRemovingAvailable());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, SelectRow_TopMarkingsNotMarkedSelected)
{
    // [GIVEN] An instrument
    addPart(u"Flute");
    createModel(); // Markings (Flute), Flute

    // [WHEN] The top markings row is selected
    m_model->selectRow(row(0));

    // [THEN] Its row doesn't show as selected
    EXPECT_FALSE(item(0)->isSelected());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, SelectedItemsType)
{
    // [GIVEN] An instrument with two staves
    addPart(u"Flute", 2);
    createModel(); // Markings (Flute), Flute

    std::shared_ptr<int> typeChanges = countEmits(&LayoutPanelTreeModel::selectedItemsTypeChanged);

    // [THEN] Nothing is selected
    EXPECT_EQ(m_model->selectedItemsType(), static_cast<int>(ItemType::UNDEFINED));

    // [WHEN] Flute is selected
    m_model->selectRow(row(1));
    EXPECT_EQ(m_model->selectedItemsType(), static_cast<int>(ItemType::PART));

    // [WHEN] The first staff, then the second staff is selected
    m_model->selectRow(childRow(1, 0));
    m_model->selectRow(childRow(1, 1));
    EXPECT_EQ(m_model->selectedItemsType(), static_cast<int>(ItemType::STAFF));

    // [WHEN] The selection is cleared
    m_model->clearSelection();
    EXPECT_EQ(m_model->selectedItemsType(), static_cast<int>(ItemType::UNDEFINED));

    // [THEN] The type changed three times
    EXPECT_EQ(*typeChanges, 3);
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, UpdateSelectedRows_SelectsInstrumentRows)
{
    // [GIVEN] Flute, Oboe in a shared-staves group, then Clarinet
    addPart(u"Flute");
    const Part* winds = addSharedPart(u"Winds");
    const Part* oboe = addPart(u"Oboe");
    const Part* clarinet = addPart(u"Clarinet");
    addToSharedPart(winds, oboe);
    createModel(); // Markings (Flute), Flute, Winds [Oboe], Clarinet

    // [WHEN] Elements of Oboe and Clarinet are selected in the score
    m_selectedElements = { addTextElement(oboe->staff(0)), addTextElement(clarinet->staff(0)) };
    m_selectionChanged.notify();

    // [THEN] Oboe's and Clarinet's rows are selected, not the group's
    EXPECT_FALSE(item(1)->isSelected());
    EXPECT_TRUE(childItem(2, 0)->isSelected());
    EXPECT_FALSE(item(2)->isSelected());
    EXPECT_TRUE(item(3)->isSelected());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, SelectRow_ExtendAcrossGroupEdge)
{
    // [GIVEN] Flute, Oboe and Clarinet in a shared-staves group, then Bassoon
    addPart(u"Flute");
    const Part* winds = addSharedPart(u"Winds");
    const Part* oboe = addPart(u"Oboe");
    const Part* clarinet = addPart(u"Clarinet");
    addPart(u"Bassoon");

    addToSharedPart(winds, oboe);
    addToSharedPart(winds, clarinet);

    createModel(); // Markings (Flute), Flute, Winds [Oboe, Clarinet], Bassoon

    // [WHEN] Flute is selected, then Oboe with Shift
    m_model->selectRow(row(1));
    m_model->selectRow(childRow(2, 0), true);

    // [THEN] The rows from Flute to Oboe are selected, in score order
    EXPECT_TRUE(item(1)->isSelected());
    EXPECT_TRUE(item(2)->isSelected());
    EXPECT_TRUE(childItem(2, 0)->isSelected());
    EXPECT_FALSE(childItem(2, 1)->isSelected());
    EXPECT_FALSE(item(3)->isSelected());

    // [WHEN] Clarinet is selected, then Bassoon with Shift
    m_model->selectRow(childRow(2, 1));
    m_model->selectRow(row(3), true);

    // [THEN] Only Clarinet and Bassoon are selected
    EXPECT_FALSE(item(1)->isSelected());
    EXPECT_FALSE(item(2)->isSelected());
    EXPECT_FALSE(childItem(2, 0)->isSelected());
    EXPECT_TRUE(childItem(2, 1)->isSelected());
    EXPECT_TRUE(item(3)->isSelected());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, SelectRow_ExtendOverGroup)
{
    // [GIVEN] Flute, Oboe and Clarinet in a shared-staves group, then Bassoon
    addPart(u"Flute");
    const Part* winds = addSharedPart(u"Winds");
    const Part* oboe = addPart(u"Oboe");
    const Part* clarinet = addPart(u"Clarinet");
    addPart(u"Bassoon");

    addToSharedPart(winds, oboe);
    addToSharedPart(winds, clarinet);

    createModel(); // Markings (Flute), Flute, Winds [Oboe, Clarinet], Bassoon

    // [WHEN] Flute is selected, then Bassoon with Shift
    m_model->selectRow(row(1));
    m_model->selectRow(row(3), true);

    // [THEN] The group's instruments are selected too
    EXPECT_TRUE(item(1)->isSelected());
    EXPECT_TRUE(item(2)->isSelected());
    EXPECT_TRUE(childItem(2, 0)->isSelected());
    EXPECT_TRUE(childItem(2, 1)->isSelected());
    EXPECT_TRUE(item(3)->isSelected());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, UpdateSelectedRows_WithoutInstrument)
{
    // [GIVEN] Two instruments, Flute selected in the panel
    addPart(u"Flute");
    addPart(u"Oboe");
    createModel(); // Markings (Flute), Flute, Oboe
    m_model->selectRow(row(1));

    // [WHEN] An element without a staff is selected in the score
    m_selectedElements = { addTextElement(nullptr) };
    m_selectionChanged.notify();

    // [THEN] Nothing is selected in the panel
    EXPECT_FALSE(item(1)->isSelected());
    EXPECT_FALSE(item(2)->isSelected());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, SetLayoutPanelVisible_Selection)
{
    // [GIVEN] Two instruments, the panel is hidden
    addPart(u"Flute");
    const Part* oboe = addPart(u"Oboe");
    createModel(); // Markings (Flute), Flute, Oboe
    m_model->setLayoutPanelVisible(false);

    // [WHEN] An element of Oboe is selected in the score
    m_selectedElements = { addTextElement(oboe->staff(0)) };
    m_selectionChanged.notify();

    // [THEN] The hidden panel doesn't follow
    EXPECT_FALSE(item(2)->isSelected());

    // [WHEN] The panel is shown
    m_model->setLayoutPanelVisible(true);

    // [THEN] Oboe's row is selected
    EXPECT_TRUE(item(2)->isSelected());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, IsAddingSystemMarkingsAvailable)
{
    // [GIVEN] Three instruments, system markings only on the top staff
    addPart(u"Flute");
    const Part* oboe = addPart(u"Oboe");
    addPart(u"Clarinet");
    createModel(); // Markings (Flute), Flute, Oboe, Clarinet

    // [THEN] Markings can be added
    EXPECT_TRUE(m_model->isAddingSystemMarkingsAvailable());

    // [WHEN] The score adds markings to Oboe
    addSystemObjects(oboe->staff(0));
    m_systemObjectStavesChanged.notify(); // Markings (Flute), Flute, Markings (Oboe), Oboe, Clarinet

    // [THEN] Markings can still be added
    EXPECT_TRUE(m_model->isAddingSystemMarkingsAvailable());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, AddSystemMarkings_SelectedInstrument)
{
    // [GIVEN] Three instruments
    addPart(u"Flute");
    addPart(u"Oboe");
    const Part* clarinet = addPart(u"Clarinet");
    createModel(); // Markings (Flute), Flute, Oboe, Clarinet

    // [THEN] Markings are added to Clarinet's top staff
    EXPECT_CALL(*m_masterParts, addSystemObjects(IDList { clarinet->staff(0)->id() }));

    // [WHEN] Clarinet is selected and markings are added
    m_model->selectRow(row(3));
    m_model->addSystemMarkings();
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, AddSystemMarkings_FirstInstrumentWithoutMarkings)
{
    // [GIVEN] Three instruments, Flute selected, it has the top markings
    addPart(u"Flute");
    const Part* oboe = addPart(u"Oboe");
    addPart(u"Clarinet");
    createModel(); // Markings (Flute), Flute, Oboe, Clarinet
    m_model->selectRow(row(1));

    // [THEN] Markings are added to Oboe, the first instrument without them
    EXPECT_CALL(*m_masterParts, addSystemObjects(IDList { oboe->staff(0)->id() }));

    // [WHEN] Markings are added
    m_model->addSystemMarkings();
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, AddSystemMarkings_AllInstrumentsHaveMarkings)
{
    // [GIVEN] Two instruments, system markings above both
    addPart(u"Flute");
    const Part* oboe = addPart(u"Oboe");
    addSystemObjects(oboe->staff(0));
    createModel(); // Markings (Flute), Flute, Markings (Oboe), Oboe

    // [THEN] No more markings can be added
    EXPECT_FALSE(m_model->isAddingSystemMarkingsAvailable());

    // [THEN] Nothing is added
    EXPECT_CALL(*m_masterParts, addSystemObjects(_)).Times(0);

    // [WHEN] Markings are added
    m_model->addSystemMarkings();
}
