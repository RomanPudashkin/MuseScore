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

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, IsRemovingAvailable_RootRows)
{
    // [GIVEN] Two instruments, system markings above Flute and Oboe
    addPart(u"Flute");
    const Part* oboe = addPart(u"Oboe");
    addSystemObjects(oboe->staff(0));
    createModel(); // Markings (Flute), Flute, Markings (Oboe), Oboe

    // [THEN] Nothing selected, nothing to remove
    EXPECT_FALSE(m_model->isRemovingAvailable());

    // [THEN] The top markings row can't be removed
    m_model->selectRow(row(0));
    EXPECT_FALSE(m_model->isRemovingAvailable());

    // [THEN] Other markings rows can
    m_model->selectRow(row(2));
    EXPECT_TRUE(m_model->isRemovingAvailable());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, IsRemovingAvailable_Staves)
{
    // [GIVEN] Flute with two staves, and Oboe with one
    addPart(u"Flute", 2);
    addPart(u"Oboe");
    createModel(); // Markings (Flute), Flute, Oboe

    // [THEN] One of Flute's staves can be removed
    m_model->selectRow(childRow(1, 0));
    EXPECT_TRUE(m_model->isRemovingAvailable());

    // [THEN] Not all of them
    selectRows({ childRow(1, 0), childRow(1, 1) });
    EXPECT_FALSE(m_model->isRemovingAvailable());

    // [THEN] Not Oboe's only staff
    m_model->selectRow(childRow(2, 0));
    EXPECT_FALSE(m_model->isRemovingAvailable());

    // [THEN] Not the "add staff" row
    m_model->selectRow(childRow(1, 2));
    EXPECT_FALSE(m_model->isRemovingAvailable());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, IsRemovingAvailable_DifferentParents)
{
    // [GIVEN] Flute with two staves, Oboe and Clarinet in a shared-staves group, then Bassoon
    addPart(u"Flute", 2);
    const Part* winds = addSharedPart(u"Winds");
    const Part* oboe = addPart(u"Oboe");
    const Part* clarinet = addPart(u"Clarinet");
    addPart(u"Bassoon");

    addToSharedPart(winds, oboe);
    addToSharedPart(winds, clarinet);

    createModel(); // Markings (Flute), Flute, Winds [Oboe, Clarinet], Bassoon

    // [WHEN] A staff of Flute and the instrument Bassoon are selected
    selectRows({ childRow(1, 0), row(3) });

    // [THEN] They can be removed together: each parent decides about its own rows
    EXPECT_TRUE(m_model->isRemovingAvailable());

    // [WHEN] Both staves of Flute and the instrument Bassoon are selected
    selectRows({ childRow(1, 0), childRow(1, 1), row(3) });

    // [THEN] They can't: Flute would have no staves left
    EXPECT_FALSE(m_model->isRemovingAvailable());

    // [THEN] An instrument of the group can be removed, also with one outside it
    m_model->selectRow(childRow(2, 0));
    EXPECT_TRUE(m_model->isRemovingAvailable());

    selectRows({ row(1), childRow(2, 0) });
    EXPECT_TRUE(m_model->isRemovingAvailable());

    // [THEN] Not all of the group's instruments: removing the group does that
    selectRows({ childRow(2, 0), childRow(2, 1) });
    EXPECT_FALSE(m_model->isRemovingAvailable());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, RemoveSelectedRows_DifferentParents)
{
    // [GIVEN] Flute with two staves, Oboe and Clarinet in a shared-staves group, then Bassoon
    const Part* flute = addPart(u"Flute", 2);
    const Part* winds = addSharedPart(u"Winds");
    const Part* oboe = addPart(u"Oboe");
    const Part* clarinet = addPart(u"Clarinet");
    const Part* bassoon = addPart(u"Bassoon");

    addToSharedPart(winds, oboe);
    addToSharedPart(winds, clarinet);

    createModel(); // Markings (Flute), Flute, Winds [Oboe, Clarinet], Bassoon

    // [THEN] Flute's staff and Bassoon are removed in one step
    EXPECT_CALL(*m_masterParts, removeItems(ItemsRemoval { IDList { bassoon->id() }, IDList { flute->staff(0)->id() }, {} })).Times(1);

    // [WHEN] Flute's first staff and Bassoon are removed
    selectRows({ childRow(1, 0), row(3) });
    m_model->removeSelectedRows();

    // [THEN] Their rows are gone
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Winds" }));
    EXPECT_EQ(groups(), (SharedGroups { { "Winds", { "Oboe", "Clarinet" } } }));
    EXPECT_EQ(childTypes(1), (ItemTypes { ItemType::STAFF, ItemType::CONTROL_ADD_STAFF }));

    // [THEN] The group goes with all its instruments, Oboe only once
    EXPECT_CALL(*m_masterParts, removeItems(ItemsRemoval { IDList { winds->id(), oboe->id(), clarinet->id() }, {}, {} })).Times(1);

    // [WHEN] The group and Oboe are removed
    selectRows({ row(2), childRow(2, 0) });
    m_model->removeSelectedRows();

    // [THEN] The group's row is gone
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute" }));
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, RemoveSelectedRows_WithoutParts)
{
    // [GIVEN] Two instruments, no part scores
    addPart(u"Flute");
    addPart(u"Oboe");
    createModel(); // Markings (Flute), Flute, Oboe

    std::shared_ptr<int> emptyChanges = countEmits(&LayoutPanelTreeModel::isEmptyChanged);

    // [THEN] Oboe is removed without asking
    EXPECT_CALL(*m_interactive, warning(_, _, _, _, _, _)).Times(0);
    EXPECT_CALL(*m_masterParts, removeItems(_)).Times(1);

    // [WHEN] Oboe is removed
    m_model->selectRow(row(2));
    m_model->removeSelectedRows();

    // [THEN] Its row is gone
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute" }));
    EXPECT_EQ(*emptyChanges, 1);
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, RemoveSelectedRows_WithParts_Confirmed)
{
    // [GIVEN] Two instruments and a part score
    addPart(u"Flute");
    addPart(u"Oboe");
    addExcerpt();
    createModel(); // Markings (Flute), Flute, Oboe

    ON_CALL(*m_interactive, buttonData(_)).WillByDefault([](IInteractive::Button button) {
        return IInteractive::ButtonData(button, "");
    });

    // [THEN] The user is asked, and says yes
    EXPECT_CALL(*m_interactive, warning(_, _, _, _, _, _))
    .WillOnce(Return(dialogResult(IInteractive::Button::Yes)));
    EXPECT_CALL(*m_masterParts, removeItems(_)).Times(1);

    // [WHEN] Oboe is removed
    m_model->selectRow(row(2));
    m_model->removeSelectedRows();
    async::processMessages(); // the answer

    // [THEN] Its row is gone
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute" }));
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, RemoveSelectedRows_WithParts_Declined)
{
    // [GIVEN] Two instruments and a part score
    addPart(u"Flute");
    addPart(u"Oboe");
    addExcerpt();
    createModel(); // Markings (Flute), Flute, Oboe

    ON_CALL(*m_interactive, buttonData(_)).WillByDefault([](IInteractive::Button button) {
        return IInteractive::ButtonData(button, "");
    });

    // [THEN] The user is asked, and says no
    EXPECT_CALL(*m_interactive, warning(_, _, _, _, _, _))
    .WillOnce(Return(dialogResult(IInteractive::Button::No)));
    EXPECT_CALL(*m_masterParts, removeItems(_)).Times(0);

    // [WHEN] Oboe is removed
    m_model->selectRow(row(2));
    m_model->removeSelectedRows();
    async::processMessages(); // the answer

    // [THEN] Its row stays
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Oboe" }));
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, RemoveSelectedRows_MarkingsAndStavesWithParts)
{
    // [GIVEN] Flute with two staves and Oboe, system markings above Flute and Oboe, and a part score
    const Part* flute = addPart(u"Flute", 2);
    const Part* oboe = addPart(u"Oboe");
    addSystemObjects(oboe->staff(0));
    addExcerpt();
    createModel(); // Markings (Flute), Flute, Markings (Oboe), Oboe

    // [THEN] Markings and staves are removed without asking
    EXPECT_CALL(*m_interactive, warning(_, _, _, _, _, _)).Times(0);
    EXPECT_CALL(*m_masterParts, removeItems(ItemsRemoval { {}, {}, { oboe->staff(0)->id() } })).Times(1);
    EXPECT_CALL(*m_masterParts, removeItems(ItemsRemoval { {}, { flute->staff(0)->id() }, {} })).Times(1);

    // [WHEN] The markings row above Oboe is removed
    m_model->selectRow(row(2));
    m_model->removeSelectedRows();

    // [THEN] Its row is gone
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Oboe" }));

    // [WHEN] Flute's first staff is removed
    m_model->selectRow(childRow(1, 0));
    m_model->removeSelectedRows();

    // [THEN] Its row is gone
    EXPECT_EQ(childTypes(1), (ItemTypes { ItemType::STAFF, ItemType::CONTROL_ADD_STAFF }));
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, RemoveSelectedRows_NotAvailable)
{
    // [GIVEN] Two instruments
    addPart(u"Flute");
    addPart(u"Oboe");
    createModel(); // Markings (Flute), Flute, Oboe

    // [THEN] Nothing is removed
    EXPECT_CALL(*m_masterParts, removeItems(_)).Times(0);

    // [WHEN] The top markings row is removed
    m_model->selectRow(row(0));
    m_model->removeSelectedRows();

    // [THEN] All rows stay
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Oboe" }));
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, RemoveSelectedRows_ScoreRemovesMarkings)
{
    // [GIVEN] Three instruments, system markings above Flute and Oboe
    addPart(u"Flute");
    const Part* oboe = addPart(u"Oboe");
    addPart(u"Clarinet");
    addSystemObjects(oboe->staff(0));
    createModel(); // Markings (Flute), Flute, Markings (Oboe), Oboe, Clarinet

    std::shared_ptr<int> resets = countEmits(&QAbstractItemModel::modelReset);

    // [THEN] Removing Clarinet also removes Oboe's markings from the score
    EXPECT_CALL(*m_masterParts, removeItems(_)).WillOnce(InvokeWithoutArgs([this, oboe]() {
        removeSystemObjects(oboe->staff(0));
        m_systemObjectStavesChanged.notify();
    }));

    // [WHEN] Clarinet is removed
    m_model->selectRow(row(4));
    m_model->removeSelectedRows();

    // [THEN] The markings row above Oboe follows the score without reloading the panel
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Oboe" }));
    EXPECT_EQ(*resets, 0);
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, RemoveSelectedRows_NotAdjacent)
{
    // [GIVEN] Three instruments
    const Part* flute = addPart(u"Flute");
    addPart(u"Oboe");
    const Part* clarinet = addPart(u"Clarinet");
    createModel(); // Markings (Flute), Flute, Oboe, Clarinet

    // [THEN] They are removed in one step
    EXPECT_CALL(*m_masterParts, removeItems(ItemsRemoval { { flute->id(), clarinet->id() }, {}, {} })).Times(1);

    // [WHEN] Flute and Clarinet are removed
    selectRows({ row(1), row(3) });
    m_model->removeSelectedRows();

    // [THEN] Only their rows are gone
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Oboe" }));
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, RemoveSelectedRows_NotAdjacent_Confirmed)
{
    // [GIVEN] Three instruments and a part score
    const Part* flute = addPart(u"Flute");
    addPart(u"Oboe");
    const Part* clarinet = addPart(u"Clarinet");
    addExcerpt();
    createModel(); // Markings (Flute), Flute, Oboe, Clarinet

    ON_CALL(*m_interactive, buttonData(_)).WillByDefault([](IInteractive::Button button) {
        return IInteractive::ButtonData(button, "");
    });

    // [THEN] The user is asked, says yes, and they are removed in one step
    EXPECT_CALL(*m_interactive, warning(_, _, _, _, _, _))
    .WillOnce(Return(dialogResult(IInteractive::Button::Yes)));
    EXPECT_CALL(*m_masterParts, removeItems(ItemsRemoval { { flute->id(), clarinet->id() }, {}, {} })).Times(1);

    // [WHEN] Flute and Clarinet are removed
    selectRows({ row(1), row(3) });
    m_model->removeSelectedRows();
    async::processMessages(); // the answer

    // [THEN] Only their rows are gone
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Oboe" }));
}
