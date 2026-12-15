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

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, IsMovingUpAndDownAvailable_Instruments)
{
    // [GIVEN] Three instruments
    addPart(u"Flute");
    addPart(u"Oboe");
    addPart(u"Clarinet");
    createModel(); // Markings (Flute), Flute, Oboe, Clarinet

    std::shared_ptr<int> downChanges = countEmits(&LayoutPanelTreeModel::isMovingDownAvailableChanged);

    // [WHEN] Flute is selected
    m_model->selectRow(row(1));

    // [THEN] It can only move down, since the top markings row stays first
    EXPECT_FALSE(m_model->isMovingUpAvailable());
    EXPECT_TRUE(m_model->isMovingDownAvailable());

    // [WHEN] Oboe is selected
    m_model->selectRow(row(2));

    // [THEN] It can move both ways
    EXPECT_TRUE(m_model->isMovingUpAvailable());
    EXPECT_TRUE(m_model->isMovingDownAvailable());

    // [WHEN] Clarinet is selected
    m_model->selectRow(row(3));

    // [THEN] It can only move up
    EXPECT_TRUE(m_model->isMovingUpAvailable());
    EXPECT_FALSE(m_model->isMovingDownAvailable());

    // [THEN] "Move down" changed only twice
    EXPECT_EQ(*downChanges, 2);
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, IsMovingUpAndDownAvailable_Staves)
{
    // [GIVEN] An instrument with three staves
    addPart(u"Flute", 3);
    createModel(); // Markings (Flute), Flute

    // [WHEN] The first staff is selected
    m_model->selectRow(childRow(1, 0));

    // [THEN] It can only move down
    EXPECT_FALSE(m_model->isMovingUpAvailable());
    EXPECT_TRUE(m_model->isMovingDownAvailable());

    // [WHEN] The last staff is selected
    m_model->selectRow(childRow(1, 2));

    // [THEN] It can't move below the "add staff" row
    EXPECT_TRUE(m_model->isMovingUpAvailable());
    EXPECT_FALSE(m_model->isMovingDownAvailable());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, IsMovingUpAndDownAvailable_AdjacentInstruments)
{
    // [GIVEN] Three instruments
    addPart(u"Flute");
    addPart(u"Oboe");
    addPart(u"Clarinet");
    createModel(); // Markings (Flute), Flute, Oboe, Clarinet

    // [WHEN] Oboe and Clarinet are selected
    selectRows({ row(2), row(3) });

    // [THEN] They can only move up
    EXPECT_TRUE(m_model->isMovingUpAvailable());
    EXPECT_FALSE(m_model->isMovingDownAvailable());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, IsMovingUpAndDownAvailable_MarkingsAndInstrument)
{
    // [GIVEN] Three instruments, system markings above Flute and Oboe
    addPart(u"Flute");
    const Part* oboe = addPart(u"Oboe");
    addPart(u"Clarinet");
    addSystemObjects(oboe->staff(0));
    createModel(); // Markings (Flute), Flute, Markings (Oboe), Oboe, Clarinet

    // [WHEN] The markings row above Oboe and Oboe are selected
    selectRows({ row(2), row(3) });

    // [THEN] Rows of different kinds can't move together
    EXPECT_FALSE(m_model->isMovingUpAvailable());
    EXPECT_FALSE(m_model->isMovingDownAvailable());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, IsMovingUpAndDownAvailable_InstrumentBetween)
{
    // [GIVEN] Four instruments
    addPart(u"Flute");
    addPart(u"Oboe");
    addPart(u"Clarinet");
    addPart(u"Bassoon");
    createModel(); // Markings (Flute), Flute, Oboe, Clarinet, Bassoon

    // [THEN] Nothing is sent to the score
    EXPECT_CALL(*m_parts, setPartsLayout(_)).Times(0);

    // [WHEN] Oboe and Bassoon are selected
    selectRows({ row(2), row(4) });

    // [THEN] They can't move, as Clarinet between them would move too
    EXPECT_FALSE(m_model->isMovingUpAvailable());
    EXPECT_FALSE(m_model->isMovingDownAvailable());

    // [WHEN] They are moved up
    m_model->moveSelectedRowsUp();

    // [THEN] Nothing moves
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Oboe", "Clarinet", "Bassoon" }));
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, IsMovingUpAndDownAvailable_MarkingsBetween)
{
    // [GIVEN] Three instruments, system markings above Flute and Clarinet
    addPart(u"Flute");
    addPart(u"Oboe");
    const Part* clarinet = addPart(u"Clarinet");
    addSystemObjects(clarinet->staff(0));
    createModel(); // Markings (Flute), Flute, Oboe, Markings (Clarinet), Clarinet

    // [WHEN] Oboe and Clarinet are selected
    selectRows({ row(2), row(4) });

    // [THEN] They can move up, with the markings row between them
    EXPECT_TRUE(m_model->isMovingUpAvailable());
    EXPECT_FALSE(m_model->isMovingDownAvailable());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, DragEnter_StaffOutOfPart_NotMoved)
{
    // [GIVEN] Flute with two staves and Oboe, system markings above Flute and Oboe
    const Part* flute = addPart(u"Flute", 2);
    const Part* oboe = addPart(u"Oboe");
    addSystemObjects(oboe->staff(0));
    createModel(); // Markings (Flute), Flute, Markings (Oboe), Oboe

    // [THEN] Nothing is sent to the score
    EXPECT_CALL(*m_parts, reorderStaves(_)).Times(0);
    EXPECT_CALL(*m_parts, setPartsLayout(_)).Times(0);

    // [WHEN] A staff of Flute is dragged onto the markings row above Oboe, and dropped
    m_model->startActiveDrag(childRow(1, 0));
    dragEnter(row(2), LayoutPanelItemType::ON_ITEM);
    m_model->endActiveDrag();

    // [THEN] Nothing moves
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Markings (Oboe)", "Oboe" }));
    EXPECT_EQ(childTypes(1), (ItemTypes { ItemType::STAFF, ItemType::STAFF, ItemType::CONTROL_ADD_STAFF }));
    EXPECT_EQ(childItem(1, 0)->id(), flute->staff(0)->id());
    EXPECT_EQ(childItem(1, 1)->id(), flute->staff(1)->id());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, MoveSelectedRowsUpAndDown)
{
    // [GIVEN] Three instruments
    addPart(u"Flute");
    addPart(u"Oboe");
    addPart(u"Clarinet");
    createModel(); // Markings (Flute), Flute, Oboe, Clarinet

    // [THEN] Each move is sent to the score
    EXPECT_CALL(*m_parts, setPartsLayout(_)).Times(2);

    // [WHEN] Oboe is moved down
    m_model->selectRow(row(2));
    m_model->moveSelectedRowsDown();

    // [THEN] Oboe is last, and still selected
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Clarinet", "Oboe" }));
    EXPECT_TRUE(item(3)->isSelected());

    // [WHEN] Oboe is moved up
    m_model->moveSelectedRowsUp();

    // [THEN] Oboe is back between Flute and Clarinet
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Oboe", "Clarinet" }));
    EXPECT_TRUE(item(2)->isSelected());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, MoveSelectedRowsUpAndDown_NotAvailable)
{
    // [GIVEN] Two instruments
    addPart(u"Flute");
    addPart(u"Oboe");
    createModel(); // Markings (Flute), Flute, Oboe

    // [THEN] Nothing is sent to the score
    EXPECT_CALL(*m_parts, setPartsLayout(_)).Times(0);

    // [WHEN] Flute is moved up and Oboe is moved down
    m_model->selectRow(row(1));
    m_model->moveSelectedRowsUp();
    m_model->selectRow(row(2));
    m_model->moveSelectedRowsDown();

    // [THEN] Nothing moves
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Oboe" }));
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, MoveSelectedRowsDown_Staff)
{
    // [GIVEN] An instrument with two staves
    const Part* flute = addPart(u"Flute", 2);
    createModel(); // Markings (Flute), Flute

    // [THEN] Only the staff order is sent to the score
    EXPECT_CALL(*m_parts, reorderStaves(_)).Times(1);
    EXPECT_CALL(*m_parts, setPartsLayout(_)).Times(0);

    // [WHEN] The first staff is moved down
    m_model->selectRow(childRow(1, 0));
    m_model->moveSelectedRowsDown();

    // [THEN] It's the last staff, above the "add staff" row
    EXPECT_EQ(childItem(1, 1)->id(), flute->staff(0)->id());
    EXPECT_FALSE(m_model->isMovingDownAvailable());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, StartActiveDrag_CollapsedWhileDragged)
{
    // [GIVEN] An expanded instrument, and a shared-staves group that isn't combined, so it can't collapse
    addPart(u"Flute");
    addSharedPart(u"Winds");
    createModel(); // Markings (Flute), Flute, Winds
    m_model->setExpanded(row(1), true);

    std::shared_ptr<int> expandedChanges = countEmits(&LayoutPanelTreeModel::expandedChanged);

    // [WHEN] The instrument is dragged
    m_model->startActiveDrag(row(1));

    // [THEN] It's shown collapsed
    EXPECT_FALSE(item(1)->isExpanded());

    // [WHEN] It's dropped
    m_model->endActiveDrag();

    // [THEN] It's expanded again
    EXPECT_TRUE(item(1)->isExpanded());
    EXPECT_EQ(*expandedChanges, 2);

    // [WHEN] The group is dragged
    m_model->startActiveDrag(row(2));

    // [THEN] It's shown collapsed
    EXPECT_FALSE(item(2)->isExpanded());

    // [WHEN] It's dropped
    m_model->endActiveDrag();

    // [THEN] It's open again
    EXPECT_TRUE(item(2)->isExpanded());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, EndActiveDrag_AppliesOrder)
{
    // [GIVEN] Three instruments
    addPart(u"Flute");
    addPart(u"Oboe");
    addPart(u"Clarinet");
    createModel(); // Markings (Flute), Flute, Oboe, Clarinet

    // [THEN] Nothing is sent to the score while dragging
    EXPECT_CALL(*m_parts, setPartsLayout(_)).Times(0);

    // [WHEN] Flute is dragged down onto Oboe, then onto Clarinet
    m_model->startActiveDrag(row(1));
    dragEnter(row(2), LayoutPanelItemType::ON_ITEM);
    dragEnter(row(3), LayoutPanelItemType::ON_ITEM);

    Mock::VerifyAndClearExpectations(m_parts.get());

    // [THEN] The order is sent once, on drop
    EXPECT_CALL(*m_parts, setPartsLayout(_)).Times(1);

    // [WHEN] Flute is dropped
    m_model->endActiveDrag();

    // [THEN] Flute is last
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Oboe", "Clarinet", "Flute" }));
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, EndActiveDrag_WithoutMoves)
{
    // [GIVEN] Two instruments
    addPart(u"Flute");
    addPart(u"Oboe");
    createModel(); // Markings (Flute), Flute, Oboe

    std::shared_ptr<int> dragChanges = countEmits(&LayoutPanelTreeModel::draggedIndexChanged);

    // [THEN] Nothing is sent to the score
    EXPECT_CALL(*m_parts, setPartsLayout(_)).Times(0);

    // [WHEN] A drag ends that never started
    m_model->endActiveDrag();

    // [THEN] Nothing is reported
    EXPECT_EQ(*dragChanges, 0);

    // [WHEN] A drag ends without moving anything
    m_model->startActiveDrag(row(1));
    m_model->endActiveDrag();
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, MoveSelectedRowsDown_MarkingsOntoMarkings)
{
    // [GIVEN] Three instruments, system markings above each of them
    addPart(u"Flute");
    const Part* oboe = addPart(u"Oboe");
    const Part* clarinet = addPart(u"Clarinet");

    addSystemObjects(oboe->staff(0));
    addSystemObjects(clarinet->staff(0));

    createModel(); // Markings (Flute), Flute, Markings (Oboe), Oboe, Markings (Clarinet), Clarinet

    std::shared_ptr<int> resets = countEmits(&QAbstractItemModel::modelReset);

    // [THEN] The score replaces Clarinet's markings with Oboe's
    EXPECT_CALL(*m_parts, setPartsLayout(_)).WillOnce(InvokeWithoutArgs([this, oboe]() {
        removeSystemObjects(oboe->staff(0));
        m_systemObjectStavesChanged.notify();
        return true;
    }));

    // [WHEN] The markings row above Oboe is moved down past Oboe, onto Clarinet's markings
    m_model->selectRow(row(2));
    m_model->moveSelectedRowsDown();

    // [THEN] One markings row is left above Clarinet, without reloading the panel
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Oboe", "Markings (Clarinet)", "Clarinet" }));
    EXPECT_EQ(*resets, 0);
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, MoveSelectedRowsUp_MarkingsRowsNotRebuiltAfterReload)
{
    // [GIVEN] Four instruments, the panel reloaded after the score added markings to Oboe
    addPart(u"Flute");
    const Part* oboe = addPart(u"Oboe");
    const Part* clarinet = addPart(u"Clarinet");
    addPart(u"Bassoon");
    createModel();

    addSystemObjects(oboe->staff(0));
    m_systemObjectStavesChanged.notify(); // Markings (Flute), Flute, Markings (Oboe), Oboe, Clarinet, Bassoon

    // [GIVEN] The score has markings on Clarinet that the panel wasn't told about
    addSystemObjects(clarinet->staff(0));

    // [WHEN] Bassoon is moved up past Clarinet
    m_model->selectRow(row(5));
    m_model->moveSelectedRowsUp();

    // [THEN] The markings rows are not rebuilt from the score
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Markings (Oboe)", "Oboe", "Bassoon", "Clarinet" }));
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, MoveSelectedRowsUp_ScoreAddsMarkings)
{
    // [GIVEN] Three instruments
    addPart(u"Flute");
    addPart(u"Oboe");
    const Part* clarinet = addPart(u"Clarinet");
    createModel(); // Markings (Flute), Flute, Oboe, Clarinet

    std::shared_ptr<int> resets = countEmits(&QAbstractItemModel::modelReset);

    // [THEN] While the order is applied, the score adds markings to Clarinet
    EXPECT_CALL(*m_parts, setPartsLayout(_)).WillOnce(InvokeWithoutArgs([this, clarinet]() {
        addSystemObjects(clarinet->staff(0));
        m_systemObjectStavesChanged.notify();
        return true;
    }));

    // [WHEN] Clarinet is moved up past Oboe
    m_model->selectRow(row(3));
    m_model->moveSelectedRowsUp();

    // [THEN] A markings row is added above Clarinet without reloading the panel
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Markings (Clarinet)", "Clarinet", "Oboe" }));
    EXPECT_EQ(*resets, 0);
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, MoveSelectedRowsUp_PartsChangeDuringMove)
{
    // [GIVEN] Three instruments
    addPart(u"Flute");
    addPart(u"Oboe");
    addPart(u"Clarinet");
    createModel(); // Markings (Flute), Flute, Oboe, Clarinet

    std::shared_ptr<int> resets = countEmits(&QAbstractItemModel::modelReset);

    // [THEN] The score reports changed instruments while the order is applied
    EXPECT_CALL(*m_parts, setPartsLayout(_)).WillOnce(InvokeWithoutArgs([this]() {
        m_partsNotifier.changed();
        return true;
    }));

    // [WHEN] Clarinet is moved up
    m_model->selectRow(row(3));
    m_model->moveSelectedRowsUp();

    // [THEN] The panel keeps its rows
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Clarinet", "Oboe" }));
    EXPECT_EQ(*resets, 0);
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, MoveSelectedRowsUp_NotationChangeDuringMove)
{
    // [GIVEN] Three instruments
    addPart(u"Flute");
    addPart(u"Oboe");
    addPart(u"Clarinet");
    createModel(); // Markings (Flute), Flute, Oboe, Clarinet

    std::shared_ptr<int> resets = countEmits(&QAbstractItemModel::modelReset);

    // [THEN] Another score becomes current while the order is applied, and the panel waits
    EXPECT_CALL(*m_parts, setPartsLayout(_)).WillOnce(InvokeWithoutArgs([this, resets]() {
        m_currentNotationChanged.notify();
        EXPECT_EQ(*resets, 0);
        return true;
    }));

    // [WHEN] Clarinet is moved up
    m_model->selectRow(row(3));
    m_model->moveSelectedRowsUp();

    // [THEN] The panel reloads once the move is done
    EXPECT_EQ(*resets, 1);
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, DragEnter_StaffRow)
{
    // [GIVEN] Flute with three staves, then Oboe in a shared-staves group, then Clarinet
    const Part* flute = addPart(u"Flute", 3);
    const Part* winds = addSharedPart(u"Winds");
    const Part* oboe = addPart(u"Oboe");
    addPart(u"Clarinet");
    addToSharedPart(winds, oboe);
    createModel(); // Markings (Flute), Flute, Winds [Oboe], Clarinet

    // [WHEN] Flute's first staff is dragged onto its third, which has the group header's row number
    m_model->startActiveDrag(childRow(1, 0));
    dragEnter(childRow(1, 2), LayoutPanelItemType::ON_ITEM);

    // [THEN] Only the staff moves, and the dragged row follows it
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Winds", "Clarinet" }));
    EXPECT_EQ(groups(), (SharedGroups { { "Winds", { "Oboe" } } }));
    EXPECT_EQ(childItem(1, 2)->id(), flute->staff(0)->id());
    EXPECT_EQ(m_model->draggedItem(), item(1)->childAtRow(2));

    m_model->endActiveDrag();

    // [WHEN] The group header is dragged onto Flute's second staff
    m_model->startActiveDrag(row(2));
    dragEnter(childRow(1, 1), LayoutPanelItemType::ON_ITEM);

    // [THEN] Same as onto Flute: the group moves above Flute, and the dragged row follows the header
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Winds", "Flute", "Clarinet" }));
    EXPECT_EQ(groups(), (SharedGroups { { "Winds", { "Oboe" } } }));
    EXPECT_EQ(m_model->draggedItem(), item(1));

    m_model->endActiveDrag();

    // [WHEN] Clarinet is dragged onto Flute's last staff
    m_model->startActiveDrag(row(3));
    dragEnter(childRow(2, 2), LayoutPanelItemType::ON_ITEM);

    // [THEN] Same as onto Flute: Clarinet moves above Flute, and there is no drop target
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Winds", "Clarinet", "Flute" }));
    EXPECT_EQ(groups(), (SharedGroups { { "Winds", { "Oboe" } } }));
    EXPECT_EQ(m_model->draggedItem(), item(2));
    EXPECT_EQ(m_model->dropTarget(), nullptr);

    m_model->endActiveDrag();

    // [WHEN] Clarinet is dragged onto Oboe's staff
    m_model->startActiveDrag(row(2));
    dragEnter(childRow(childRow(1, 0), 0), LayoutPanelItemType::ON_ITEM);

    // [THEN] Same as onto the group: nothing moves, and the group is the drop target
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Winds", "Clarinet", "Flute" }));
    EXPECT_EQ(groups(), (SharedGroups { { "Winds", { "Oboe" } } }));
    EXPECT_EQ(m_model->dropTarget(), item(1));
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, DragEnter_OtherGroup_JoinsOnDrop)
{
    // [GIVEN] Flute, Oboe in a shared-staves group, then Clarinet
    addPart(u"Flute");
    const Part* winds = addSharedPart(u"Winds");
    const Part* oboe = addPart(u"Oboe");
    const Part* clarinet = addPart(u"Clarinet");
    addToSharedPart(winds, oboe);
    createModel(); // Markings (Flute), Flute, Winds [Oboe], Clarinet

    // [WHEN] Clarinet is dragged onto Oboe
    m_model->startActiveDrag(row(3));
    dragEnter(childRow(2, 0), LayoutPanelItemType::ON_ITEM);

    // [THEN] Nothing moves, and the group is the drop target
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Winds", "Clarinet" }));
    EXPECT_EQ(groups(), (SharedGroups { { "Winds", { "Oboe" } } }));
    EXPECT_EQ(m_model->dropTarget(), item(2));

    // [WHEN] Clarinet is dropped
    EXPECT_CALL(*m_parts, movePartsToSharedPart(IDList { clarinet->id() }, winds->id())).WillOnce(Return(true));
    EXPECT_CALL(*m_parts, setPartsLayout(_)).Times(0);
    m_model->endActiveDrag();

    // [THEN] Clarinet joins the group, and there is no drop target
    EXPECT_EQ(m_model->dropTarget(), nullptr);
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, EndActiveDrag_BackOntoOwnGroup_RestoresOrder)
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

    // [WHEN] Clarinet is dragged onto Bassoon, out of the group, then back onto Oboe
    m_model->startActiveDrag(childRow(2, 1));
    dragEnter(row(3), LayoutPanelItemType::ON_ITEM);
    dragEnter(childRow(2, 0), LayoutPanelItemType::ON_ITEM);

    // [THEN] The group is the drop target
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Winds", "Bassoon", "Clarinet" }));
    EXPECT_EQ(groups(), (SharedGroups { { "Winds", { "Oboe" } } }));
    EXPECT_EQ(m_model->dropTarget(), item(2));

    // [THEN] On drop, the score is unchanged
    EXPECT_CALL(*m_parts, movePartsToSharedPart(IDList { clarinet->id() }, winds->id())).WillOnce(Return(false));
    EXPECT_CALL(*m_parts, setPartsLayout(_)).Times(0);

    // [WHEN] Clarinet is dropped
    m_model->endActiveDrag();

    // [THEN] Clarinet is back in its place in the group
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Winds", "Bassoon" }));
    EXPECT_EQ(groups(), (SharedGroups { { "Winds", { "Oboe", "Clarinet" } } }));
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, DragEnter_BelowGroup_MovesAfterGroup)
{
    // [GIVEN] Clarinet, then Flute, Oboe in a shared-staves group
    addPart(u"Flute");
    addPart(u"Clarinet");
    const Part* winds = addSharedPart(u"Winds");
    const Part* oboe = addPart(u"Oboe");
    addToSharedPart(winds, oboe);
    createModel(); // Markings (Flute), Flute, Clarinet, Winds [Oboe]

    // [WHEN] Clarinet is dragged into the gap below the group
    m_model->startActiveDrag(row(2));
    dragEnter(childRow(3, 0), LayoutPanelItemType::BELOW_ITEM);

    // [THEN] Clarinet moves after the group, which isn't the drop target
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Winds", "Clarinet" }));
    EXPECT_EQ(groups(), (SharedGroups { { "Winds", { "Oboe" } } }));
    EXPECT_EQ(m_model->dropTarget(), nullptr);

    // [WHEN] Clarinet is dropped
    EXPECT_CALL(*m_parts, movePartsToSharedPart(_, _)).Times(0);
    EXPECT_CALL(*m_parts, setPartsLayout(_)).Times(1);
    m_model->endActiveDrag();
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, DragEnter_OffGroup_ClearsDropTarget)
{
    // [GIVEN] Flute, Oboe in a shared-staves group, then Clarinet
    addPart(u"Flute");
    const Part* winds = addSharedPart(u"Winds");
    const Part* oboe = addPart(u"Oboe");
    addPart(u"Clarinet");
    addToSharedPart(winds, oboe);
    createModel(); // Markings (Flute), Flute, Winds [Oboe], Clarinet

    // [WHEN] Clarinet is dragged onto Oboe, then back onto its own row
    m_model->startActiveDrag(row(3));
    dragEnter(childRow(2, 0), LayoutPanelItemType::ON_ITEM);
    dragEnter(row(3), LayoutPanelItemType::ON_ITEM);

    // [THEN] The group is no longer the drop target
    EXPECT_EQ(m_model->dropTarget(), nullptr);

    // [WHEN] Clarinet is dropped
    EXPECT_CALL(*m_parts, movePartsToSharedPart(_, _)).Times(0);
    m_model->endActiveDrag();
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, DragLeave_NoGroupJoined)
{
    // [GIVEN] Flute, Oboe in a shared-staves group, then Clarinet
    addPart(u"Flute");
    const Part* winds = addSharedPart(u"Winds");
    const Part* oboe = addPart(u"Oboe");
    addPart(u"Clarinet");
    addToSharedPart(winds, oboe);
    createModel(); // Markings (Flute), Flute, Winds [Oboe], Clarinet

    // [WHEN] Clarinet is dragged onto Oboe, then off all rows
    m_model->startActiveDrag(row(3));
    dragEnter(childRow(2, 0), LayoutPanelItemType::ON_ITEM);
    dragLeave(childRow(2, 0));

    // [THEN] The group is no longer the drop target
    EXPECT_EQ(m_model->dropTarget(), nullptr);

    // [WHEN] Clarinet is dropped
    EXPECT_CALL(*m_parts, movePartsToSharedPart(_, _)).Times(0);
    m_model->endActiveDrag();
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, DragEnter_MemberOutOfGroup)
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

    // [WHEN] Clarinet is dragged onto Bassoon
    m_model->startActiveDrag(childRow(2, 1));
    dragEnter(row(3), LayoutPanelItemType::ON_ITEM);

    // [THEN] Clarinet moves below Bassoon, out of the group, which the up/down buttons can't do
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Winds", "Bassoon", "Clarinet" }));
    EXPECT_EQ(groups(), (SharedGroups { { "Winds", { "Oboe" } } }));

    // [THEN] On drop, the move and the leave are sent to the score at once
    EXPECT_CALL(*m_parts, setPartsLayout(_)).Times(1);
    EXPECT_CALL(*m_parts, movePartsToSharedPart(_, _)).Times(0);

    // [WHEN] Clarinet is dropped
    m_model->endActiveDrag();

    // [WHEN] Oboe, the group's only instrument now, is dragged onto Bassoon
    m_model->startActiveDrag(childRow(2, 0));
    dragEnter(row(3), LayoutPanelItemType::ON_ITEM);

    // [THEN] Oboe stays in the group
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Winds", "Bassoon", "Clarinet" }));
    EXPECT_EQ(groups(), (SharedGroups { { "Winds", { "Oboe" } } }));

    // [THEN] On drop, nothing is sent to the score
    EXPECT_CALL(*m_parts, setPartsLayout(_)).Times(0);

    // [WHEN] Oboe is dropped
    m_model->endActiveDrag();
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, MoveSelectedRowsUp_MarkingsOutOfGroup)
{
    // [GIVEN] Flute, Oboe and Clarinet in a shared-staves group, system markings above Flute and Oboe
    const Part* flute = addPart(u"Flute");
    const Part* winds = addSharedPart(u"Winds");
    const Part* oboe = addPart(u"Oboe");
    const Part* clarinet = addPart(u"Clarinet");

    addToSharedPart(winds, oboe);
    addToSharedPart(winds, clarinet);

    addSystemObjects(oboe->staff(0));

    createModel(); // Markings (Flute), Flute, Winds [Markings (Oboe), Oboe, Clarinet]

    // [THEN] The markings can move up
    m_model->selectRow(childRow(2, 0));
    EXPECT_TRUE(m_model->isMovingUpAvailable());

    // [THEN] The new order is applied to the score, the markings move to the group's staff
    INotationParts::PartsLayout expected;
    expected.parts = { { flute->id() }, { winds->id() }, { oboe->id(), winds->id() }, { clarinet->id(), winds->id() } };
    expected.systemObjects = { { oboe->staff(0)->id(), winds->staff(0)->id() } };
    EXPECT_CALL(*m_parts, setPartsLayout(expected));

    // [WHEN] The markings are moved up
    m_model->moveSelectedRowsUp();

    // [THEN] They leave the group, above it
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Markings (Winds)", "Winds" }));
    EXPECT_EQ(groups(), (SharedGroups { { "Winds", { "Oboe", "Clarinet" } } }));
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, DragLeave_PreviousRow_KeepsDropTarget)
{
    // [GIVEN] Flute, Oboe in a shared-staves group, then Clarinet
    addPart(u"Flute");
    const Part* winds = addSharedPart(u"Winds");
    const Part* oboe = addPart(u"Oboe");
    addPart(u"Clarinet");
    addToSharedPart(winds, oboe);
    createModel(); // Markings (Flute), Flute, Winds [Oboe], Clarinet

    // [WHEN] Clarinet is dragged onto Oboe, and Clarinet's own row reports the leave after that
    m_model->startActiveDrag(row(3));
    dragEnter(childRow(2, 0), LayoutPanelItemType::ON_ITEM);
    dragLeave(row(3));

    // [THEN] The group is still the drop target
    EXPECT_EQ(m_model->dropTarget(), item(2));
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, EndActiveDrag_PendingDragEnter_JoinsGroup)
{
    // [GIVEN] Flute, Oboe in a shared-staves group, then Clarinet
    addPart(u"Flute");
    const Part* winds = addSharedPart(u"Winds");
    const Part* oboe = addPart(u"Oboe");
    const Part* clarinet = addPart(u"Clarinet");
    addToSharedPart(winds, oboe);
    createModel(); // Markings (Flute), Flute, Winds [Oboe], Clarinet

    // [GIVEN] Clarinet is dragged onto Oboe, and the panel hasn't handled it yet
    m_model->startActiveDrag(row(3));
    m_model->dragEnter(childRow(2, 0), LayoutPanelItemType::ON_ITEM);

    // [THEN] On drop, Clarinet joins the group
    EXPECT_CALL(*m_parts, movePartsToSharedPart(IDList { clarinet->id() }, winds->id())).WillOnce(Return(true));
    EXPECT_CALL(*m_parts, setPartsLayout(_)).Times(0);

    // [WHEN] Clarinet is dropped
    m_model->endActiveDrag();
}
