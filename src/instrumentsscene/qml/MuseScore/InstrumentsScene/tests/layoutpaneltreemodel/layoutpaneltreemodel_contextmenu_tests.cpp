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

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, RowContextMenuItems_Instruments)
{
    // [GIVEN] Two instruments
    addPart(u"Flute");
    addPart(u"Oboe");
    createModel(); // Markings (Flute), Flute, Oboe

    // [WHEN] Oboe is selected
    m_model->selectRow(row(2));

    // [THEN] It can be removed, or moved into a new group
    EXPECT_EQ(rowContextMenuTitles(), (QStringList { QString("Remove instrument(s)"), QString("Move to shared stave group") }));
    EXPECT_EQ(moveToGroupMenuTitles(), QStringList { QString("New group with instrument(s)") });
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, RowContextMenuItems_Markings)
{
    // [GIVEN] Two instruments, system markings above Flute and Oboe
    addPart(u"Flute");
    const Part* oboe = addPart(u"Oboe");
    addSystemObjects(oboe->staff(0));
    createModel(); // Markings (Flute), Flute, Markings (Oboe), Oboe

    // [WHEN] The markings row above Oboe is selected
    m_model->selectRow(row(2));

    // [THEN] The markings can be removed
    EXPECT_EQ(rowContextMenuTitles(), QStringList { QString("Remove system markings") });

    // [WHEN] The markings row and Oboe are selected
    selectRows({ row(2), row(3) });

    // [THEN] Both can be removed, and Oboe moved into a group; the markings stay
    EXPECT_EQ(rowContextMenuTitles(), (QStringList { QString("Remove selected"), QString("Move to shared stave group") }));
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, RowContextMenuItems_NoMenu)
{
    // [GIVEN] Flute with two staves, then Oboe in a shared-staves group
    addPart(u"Flute", 2);
    const Part* winds = addSharedPart(u"Winds");
    const Part* oboe = addPart(u"Oboe");
    addToSharedPart(winds, oboe);
    createModel(); // Markings (Flute), Flute, Winds [Oboe]

    // [WHEN] A staff is selected
    m_model->selectRow(childRow(1, 0));

    // [THEN] There's no menu
    EXPECT_TRUE(rowContextMenuTitles().isEmpty());

    // [WHEN] The group header is selected
    m_model->selectRow(row(2));

    // [THEN] There's no menu either
    EXPECT_TRUE(rowContextMenuTitles().isEmpty());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, HandleRowContextMenuItem_Remove)
{
    // [GIVEN] Two instruments, Oboe selected
    addPart(u"Flute");
    const Part* oboe = addPart(u"Oboe");
    createModel(); // Markings (Flute), Flute, Oboe
    m_model->selectRow(row(2));

    // [THEN] Oboe is removed
    EXPECT_CALL(*m_masterParts, removeItems(ItemsRemoval { { oboe->id() }, {}, {} })).Times(1);

    // [WHEN] "Remove instrument(s)" is chosen
    m_model->handleRowContextMenuItem(QString("remove"));
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, RowContextMenuItems_MoveToGroup)
{
    // [GIVEN] Flute, then Oboe in group Winds, then Clarinet in group Reeds, then Piano with two staves
    addPart(u"Flute");
    const Part* winds = addSharedPart(u"Winds");
    const Part* oboe = addPart(u"Oboe");
    const Part* reeds = addSharedPart(u"Reeds");
    const Part* clarinet = addPart(u"Clarinet");
    addPart(u"Piano", 2);

    addToSharedPart(winds, oboe);
    addToSharedPart(reeds, clarinet);

    createModel(); // Markings (Flute), Flute, Winds [Oboe], Reeds [Clarinet], Piano

    // [WHEN] Flute is selected
    m_model->selectRow(row(1));

    // [THEN] It can be moved into either group
    EXPECT_EQ(rowContextMenuTitles(), (QStringList { QString("Remove instrument(s)"), QString("Move to shared stave group") }));
    EXPECT_EQ(moveToGroupMenuIds(), (QStringList { moveToGroupMenuId(winds), moveToGroupMenuId(reeds) }));

    // [THEN] A new group comes after the groups, below a separator
    const QStringList titles = moveToGroupMenuTitles();
    ASSERT_EQ(titles.size(), 4);
    EXPECT_EQ(titles.at(2), QString());

    // [WHEN] Oboe is selected
    m_model->selectRow(childRow(2, 0));

    // [THEN] Not into its own group
    EXPECT_EQ(moveToGroupMenuIds(), QStringList { moveToGroupMenuId(reeds) });

    // [WHEN] Flute and Oboe are selected
    selectRows({ row(1), childRow(2, 0) });

    // [THEN] Into either group, as they aren't all in Winds
    EXPECT_EQ(moveToGroupMenuIds(), (QStringList { moveToGroupMenuId(winds), moveToGroupMenuId(reeds) }));

    // [WHEN] Oboe and Piano are selected
    selectRows({ childRow(2, 0), row(4) });

    // [THEN] Not into Winds: Piano can't share staves, and Oboe is already in Winds
    EXPECT_EQ(moveToGroupMenuIds(), QStringList { moveToGroupMenuId(reeds) });
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, RowContextMenuItems_MoveToGroup_PartScore)
{
    // [GIVEN] A part score with Flute and Oboe; in the main score, Oboe is in a group
    const Part* flute = addPart(u"Flute");
    const Part* winds = addSharedPart(u"Winds");
    const Part* oboe = addPart(u"Oboe");
    addToSharedPart(winds, oboe);
    showPartScore({ flute, oboe });
    createModel(); // Flute, Oboe

    // [WHEN] Flute is selected
    m_model->selectRow(row(0));

    // [THEN] Groups aren't offered in part scores
    EXPECT_EQ(rowContextMenuTitles(), QStringList { QString("Remove instrument(s)") });
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, RowContextMenuItems_RemoveDisabled)
{
    // [GIVEN] A part score with Flute, and no Oboe; Oboe is shown
    const Part* flute = addPart(u"Flute");
    addPart(u"Oboe");
    showPartScore({ flute });
    createModel();
    m_model->showOtherInstruments(); // Flute, Oboe

    // [WHEN] Flute is selected
    m_model->selectRow(row(0));

    // [THEN] It can be removed
    EXPECT_TRUE(m_model->rowContextMenuItems().at(0).toMap().value("enabled").toBool());

    // [WHEN] Oboe is selected
    m_model->selectRow(row(1));

    // [THEN] Remove is offered, but disabled
    EXPECT_EQ(rowContextMenuTitles(), QStringList { QString("Remove instrument(s)") });
    EXPECT_FALSE(m_model->rowContextMenuItems().at(0).toMap().value("enabled").toBool());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, HandleRowContextMenuItem_MoveToGroup)
{
    // [GIVEN] Flute, then Oboe in group Winds, then Clarinet
    const Part* flute = addPart(u"Flute");
    const Part* winds = addSharedPart(u"Winds");
    const Part* oboe = addPart(u"Oboe");
    const Part* clarinet = addPart(u"Clarinet");

    addToSharedPart(winds, oboe);
    m_score->style().set(Sid::enableStaveSharing, true);

    createModel(); // Markings (Flute), Flute, Winds [Oboe], Clarinet

    // [THEN] Flute and Clarinet join Winds, in the panel's order
    EXPECT_CALL(*m_parts, movePartsToSharedPart(IDList { flute->id(), clarinet->id() }, winds->id())).Times(1);

    // [WHEN] Clarinet and Flute are selected, and Winds is chosen
    selectRows({ row(3), row(1) });
    m_model->handleRowContextMenuItem(moveToGroupMenuId(winds));

    // [THEN] Winds is open to show its new instruments
    EXPECT_TRUE(item(2)->isExpanded());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, HandleRowContextMenuItem_NewGroup)
{
    // [GIVEN] Three instruments, stave sharing off
    const Part* flute = addPart(u"Flute");
    addPart(u"Oboe");
    const Part* clarinet = addPart(u"Clarinet");
    createModel(); // Markings (Flute), Flute, Oboe, Clarinet

    // [THEN] Flute and Clarinet form a group, in the panel's order, without a separate stave sharing toggle
    EXPECT_CALL(*m_parts, toggleStaveSharing(_)).Times(0);
    EXPECT_CALL(*m_parts, movePartsToNewSharedPart(IDList { flute->id(), clarinet->id() })).WillOnce(InvokeWithoutArgs([this]() {
        return static_cast<const SharedPart*>(addSharedPart(u"Brass"));
    }));

    // [WHEN] Clarinet and Flute are selected, and a new group is chosen
    selectRows({ row(3), row(1) });
    m_model->handleRowContextMenuItem(QString("move-to-new-group"));

    // [WHEN] The score turns on stave sharing, and the panel reloads with the new group
    m_score->style().set(Sid::enableStaveSharing, true);
    m_partsNotifier.changed();

    // [THEN] The group can collapse, and is open
    EXPECT_EQ(item(4)->type(), ItemType::SHARED_PART);
    EXPECT_TRUE(item(4)->isExpandable());
    EXPECT_TRUE(item(4)->isExpanded());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, RowContextMenuItems_CantShare)
{
    // [GIVEN] Piano with two staves, stave sharing off
    addPart(u"Piano", 2);
    createModel(); // Markings (Piano), Piano

    // [WHEN] Piano is selected
    m_model->selectRow(row(1));

    // [THEN] It can only be removed, as it can't share staves
    EXPECT_EQ(rowContextMenuTitles(), QStringList { QString("Remove instrument(s)") });

    // [THEN] Stave sharing stays off, and no group is made
    EXPECT_CALL(*m_parts, toggleStaveSharing(_)).Times(0);
    EXPECT_CALL(*m_parts, movePartsToNewSharedPart(_)).Times(0);

    // [WHEN] A new group is chosen anyway
    m_model->handleRowContextMenuItem(QString("move-to-new-group"));
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, HandleRowContextMenuItem_NewGroup_SomeCantShare)
{
    // [GIVEN] Piano with two staves, then Flute, stave sharing on
    addPart(u"Piano", 2);
    const Part* flute = addPart(u"Flute");
    m_score->style().set(Sid::enableStaveSharing, true);
    createModel(); // Markings (Piano), Piano, Flute

    // [THEN] Only Flute forms the group
    EXPECT_CALL(*m_parts, movePartsToNewSharedPart(IDList { flute->id() })).Times(1);

    // [WHEN] Piano and Flute are selected, and a new group is chosen
    selectRows({ row(1), row(2) });
    m_model->handleRowContextMenuItem(QString("move-to-new-group"));
}
