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

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, Load_BuildsRowsInScoreOrder)
{
    // [GIVEN] Flute with two staves and Oboe, system markings above Flute and Oboe
    const Part* flute = addPart(u"Flute", 2);
    const Part* oboe = addPart(u"Oboe");
    addSystemObjects(oboe->staff(0));

    // [WHEN] The panel is loaded
    createModel();

    // [THEN] Each instrument has a markings row above it
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Markings (Oboe)", "Oboe" }));

    // [THEN] An instrument row has its staves, then the "add staff" row
    EXPECT_EQ(childTypes(1), (ItemTypes { ItemType::STAFF, ItemType::STAFF, ItemType::CONTROL_ADD_STAFF }));
    EXPECT_EQ(childItem(1, 0)->id(), flute->staff(0)->id());
    EXPECT_EQ(childItem(1, 1)->id(), flute->staff(1)->id());
    EXPECT_FALSE(m_model->isEmpty());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, Load_MarkingsBelowBottomStaff)
{
    // [GIVEN] Flute, and Oboe with two staves, system markings on the top staff and below the bottom staff
    addPart(u"Flute");
    const Part* oboe = addPart(u"Oboe", 2);
    addSystemObjects(oboe->staff(1), true);

    // [WHEN] The panel is loaded
    createModel();

    // [THEN] The markings row is below Oboe
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Oboe", "Markings (Oboe, staff 2)" }));
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, Load_EndsActiveDrag)
{
    // [GIVEN] An instrument being dragged
    addPart(u"Flute");
    addPart(u"Oboe");
    createModel(); // Markings (Flute), Flute, Oboe
    m_model->startActiveDrag(row(1));

    // [WHEN] The panel reloads
    m_partsNotifier.changed();

    // [THEN] Nothing is dragged any more
    EXPECT_EQ(m_model->draggedItem(), nullptr);

    // [THEN] Ending the drag sends nothing to the score
    EXPECT_CALL(*m_parts, setPartsLayout(_)).Times(0);
    m_model->endActiveDrag();
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, Load_GroupedInstrumentWithoutAddStaffRow)
{
    // [GIVEN] Flute, and Oboe in a shared-staves group
    addPart(u"Flute");
    const Part* winds = addSharedPart(u"Winds");
    const Part* oboe = addPart(u"Oboe");
    addToSharedPart(winds, oboe);

    // [WHEN] The panel is loaded
    createModel();

    // [THEN] The group has its own row, with Oboe's row but no staff rows of its own
    ASSERT_EQ(rowCount(), 3);
    EXPECT_EQ(item(2)->type(), ItemType::SHARED_PART);
    EXPECT_EQ(item(2)->id(), winds->id());
    EXPECT_EQ(childTypes(2), (ItemTypes { ItemType::PART }));
    EXPECT_EQ(childItem(2, 0)->id(), oboe->id());

    // [THEN] Flute has the "add staff" row, Oboe only its staff
    EXPECT_EQ(childTypes(1), (ItemTypes { ItemType::STAFF, ItemType::CONTROL_ADD_STAFF }));
    EXPECT_EQ(childTypes(childItem(2, 0)), (ItemTypes { ItemType::STAFF }));

    // [THEN] Oboe's staff is the last child
    EXPECT_TRUE(childItem(2, 0)->childAtRow(0)->isLastChild());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, SharedPartsChanged_FirstMemberLeaves_OthersStay)
{
    // [GIVEN] Flute, and Oboe and Clarinet in a shared-staves group
    addPart(u"Flute");
    const Part* winds = addSharedPart(u"Winds");
    const Part* oboe = addPart(u"Oboe");
    const Part* clarinet = addPart(u"Clarinet");

    addToSharedPart(winds, oboe);
    addToSharedPart(winds, clarinet);

    createModel(); // Markings (Flute), Flute, Winds [Oboe, Clarinet]

    std::shared_ptr<int> resets = countEmits(&QAbstractItemModel::modelReset);

    // [WHEN] Oboe leaves the group on the score
    toSharedPart(m_score->partById(winds->id()))->removeOriginPart(m_score->partById(oboe->id()));
    m_sharedPartsChanged.notify();

    // [THEN] Oboe moves out after the group and gets the "add staff" row, Clarinet stays in it, without reloading the panel
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Winds", "Oboe" }));
    EXPECT_EQ(groups(), (SharedGroups { { "Winds", { "Clarinet" } } }));
    EXPECT_EQ(childTypes(3), (ItemTypes { ItemType::STAFF, ItemType::CONTROL_ADD_STAFF }));
    EXPECT_EQ(*resets, 0);
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, SharedPartsChanged_InstrumentJoinsGroup)
{
    // [GIVEN] Flute, an empty shared-staves group, then Oboe
    addPart(u"Flute");
    const Part* winds = addSharedPart(u"Winds");
    const Part* oboe = addPart(u"Oboe");
    createModel(); // Markings (Flute), Flute, Winds, Oboe

    // [WHEN] Oboe joins the group on the score
    addToSharedPart(winds, oboe);
    m_sharedPartsChanged.notify();

    // [THEN] Oboe is in the group, without the "add staff" row
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Winds" }));
    EXPECT_EQ(groups(), (SharedGroups { { "Winds", { "Oboe" } } }));
    EXPECT_EQ(childTypes(childItem(2, 0)), (ItemTypes { ItemType::STAFF }));
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, Load_MarkingsInsideSharedGroup)
{
    // [GIVEN] Flute, and Oboe and Clarinet in a shared-staves group, system markings above Clarinet
    addPart(u"Flute");
    const Part* winds = addSharedPart(u"Winds");
    const Part* oboe = addPart(u"Oboe");
    const Part* clarinet = addPart(u"Clarinet");

    addToSharedPart(winds, oboe);
    addToSharedPart(winds, clarinet);

    addSystemObjects(clarinet->staff(0));

    // [WHEN] The panel is loaded
    createModel();

    // [THEN] The markings row sits inside the group
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Winds" }));
    EXPECT_EQ(groups(), (SharedGroups { { "Winds", { "Oboe", "Markings (Clarinet)", "Clarinet" } } }));

    // [THEN] Oboe and Clarinet both belong to the group, Clarinet as its last row
    const PartTreeItem* oboeItem = qobject_cast<const PartTreeItem*>(childItem(2, 0));
    const PartTreeItem* clarinetItem = qobject_cast<const PartTreeItem*>(childItem(2, 2));
    ASSERT_TRUE(oboeItem && clarinetItem);

    EXPECT_EQ(oboeItem->sharedGroupHeader(), item(2));
    EXPECT_EQ(clarinetItem->sharedGroupHeader(), item(2));
    EXPECT_TRUE(clarinetItem->isLastChild());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, Load_PartScore)
{
    // [GIVEN] A part score with Clarinet, then Flute, and no Oboe; system markings above Oboe
    const Part* flute = addPart(u"Flute");
    const Part* oboe = addPart(u"Oboe");
    const Part* clarinet = addPart(u"Clarinet");
    addSystemObjects(oboe->staff(0));
    showPartScore({ clarinet, flute });

    // [WHEN] The panel is loaded
    createModel();

    // [THEN] The instruments follow the part score's order, Oboe is hidden, and there are no markings rows
    EXPECT_EQ(topLevelRows(), (Rows { "Clarinet", "Flute" }));
    EXPECT_TRUE(m_model->hasHiddenOtherInstruments());
    EXPECT_FALSE(m_model->isMasterScore());
    EXPECT_FALSE(m_model->isAddingSystemMarkingsAvailable());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, Load_PartScoreWithoutSharedStaves)
{
    // [GIVEN] A part score with Flute and Oboe; in the main score, Oboe is combined onto shared staves
    const Part* flute = addPart(u"Flute");
    const Part* winds = addSharedPart(u"Winds");
    const Part* oboe = addPart(u"Oboe");
    addToSharedPart(winds, oboe);
    m_score->style().set(Sid::enableStaveSharing, true);
    showPartScore({ flute, oboe });

    // [WHEN] The panel is loaded
    createModel();

    // [THEN] There's no group row, and nothing is hidden
    EXPECT_EQ(topLevelRows(), (Rows { "Flute", "Oboe" }));
    EXPECT_FALSE(m_model->hasHiddenOtherInstruments());

    // [THEN] Oboe isn't in a group
    const PartTreeItem* oboeItem = qobject_cast<const PartTreeItem*>(item(1));
    ASSERT_TRUE(oboeItem);
    EXPECT_EQ(oboeItem->sharedGroupHeader(), nullptr);
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, ShowOtherInstruments)
{
    // [GIVEN] A part score with Clarinet, then Flute, and no Oboe
    const Part* flute = addPart(u"Flute");
    addPart(u"Oboe");
    const Part* clarinet = addPart(u"Clarinet");
    showPartScore({ clarinet, flute });
    createModel(); // Clarinet, Flute

    std::shared_ptr<int> hiddenChanges = countEmits(&LayoutPanelTreeModel::hasHiddenOtherInstrumentsChanged);

    // [WHEN] The other instruments are shown
    m_model->showOtherInstruments();

    // [THEN] Oboe is listed last
    EXPECT_EQ(topLevelRows(), (Rows { "Clarinet", "Flute", "Oboe" }));
    EXPECT_FALSE(m_model->hasHiddenOtherInstruments());
    EXPECT_EQ(*hiddenChanges, 1);

    // [THEN] Oboe can't get a staff
    EXPECT_EQ(childTypes(1), (ItemTypes { ItemType::STAFF, ItemType::CONTROL_ADD_STAFF }));
    EXPECT_EQ(childTypes(2), (ItemTypes { ItemType::STAFF }));
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, ShowOtherInstruments_KeptOnReload)
{
    // [GIVEN] A part score with Flute, and no Oboe; Oboe is shown
    const Part* flute = addPart(u"Flute");
    addPart(u"Oboe");
    showPartScore({ flute });
    createModel();
    m_model->showOtherInstruments(); // Flute, Oboe

    std::shared_ptr<int> resets = countEmits(&QAbstractItemModel::modelReset);

    // [WHEN] The part score's instruments change
    m_partsNotifier.changed();

    // [THEN] The panel reloads, and Oboe stays listed
    EXPECT_EQ(*resets, 1);
    EXPECT_EQ(topLevelRows(), (Rows { "Flute", "Oboe" }));
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, ShowOtherInstruments_ResetOnNotationChanged)
{
    // [GIVEN] A part score with Flute, and no Oboe; Oboe is shown
    const Part* flute = addPart(u"Flute");
    addPart(u"Oboe");
    showPartScore({ flute });
    createModel();
    m_model->showOtherInstruments(); // Flute, Oboe

    // [WHEN] Another score becomes current
    m_currentNotationChanged.notify();

    // [THEN] Oboe is hidden again
    EXPECT_EQ(topLevelRows(), Rows { "Flute" });
    EXPECT_TRUE(m_model->hasHiddenOtherInstruments());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, Load_ReadsScoreSettings)
{
    // [GIVEN] A score with stave sharing on and empty staves hidden
    addPart(u"Flute");
    m_score->style().set(Sid::enableStaveSharing, true);
    m_score->style().set(Sid::hideEmptyStaves, true);

    // [WHEN] The panel is loaded
    createModel();

    // [THEN] The panel shows the score's name and settings
    EXPECT_EQ(m_model->scoreName(), QString("Score"));
    EXPECT_TRUE(m_model->isMasterScore());
    EXPECT_TRUE(m_model->isAddingAvailable());
    EXPECT_TRUE(m_model->isStaveSharingEnabled());
    EXPECT_TRUE(m_model->isHideEmptyStavesEnabled());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, Index_ParentAndData)
{
    // [GIVEN] An instrument with one staff
    addPart(u"Flute");
    createModel(); // Markings (Flute), Flute

    const QModelIndex partIndex = row(1);
    const QModelIndex staffIndex = childRow(1, 0);

    // [THEN] A staff row's parent is its instrument row, and instrument rows have no parent
    EXPECT_EQ(m_model->parent(staffIndex), partIndex);
    EXPECT_FALSE(m_model->parent(partIndex).isValid());
    EXPECT_EQ(m_model->rowCount(partIndex), 2);
    EXPECT_EQ(m_model->columnCount(QModelIndex()), 1);

    // [THEN] There are no rows past the end
    EXPECT_FALSE(m_model->index(2, 0, QModelIndex()).isValid());
    EXPECT_FALSE(m_model->index(2, 0, partIndex).isValid());

    // [THEN] Only the "item" role gives the row's item
    const int itemRole = m_model->roleNames().key("item");
    EXPECT_EQ(m_model->data(staffIndex, itemRole).value<AbstractLayoutPanelTreeItem*>(), item(1)->childAtRow(0));
    EXPECT_FALSE(m_model->data(staffIndex, Qt::DisplayRole).isValid());
    EXPECT_FALSE(m_model->data(QModelIndex(), itemRole).isValid());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, SetupPartsConnections_SystemObjectStavesChanged)
{
    // [GIVEN] Three instruments
    addPart(u"Flute");
    addPart(u"Oboe");
    const Part* clarinet = addPart(u"Clarinet");
    createModel(); // Markings (Flute), Flute, Oboe, Clarinet

    std::shared_ptr<int> resets = countEmits(&QAbstractItemModel::modelReset);

    // [WHEN] The score adds markings to Clarinet
    addSystemObjects(clarinet->staff(0));
    m_systemObjectStavesChanged.notify();

    // [THEN] The panel reloads with a markings row above Clarinet
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Oboe", "Markings (Clarinet)", "Clarinet" }));
    EXPECT_EQ(*resets, 1);
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, OnScoreChanged_UpdatesSettings)
{
    // [GIVEN] An instrument
    addPart(u"Flute");
    createModel();

    std::shared_ptr<int> hideChanges = countEmits(&LayoutPanelTreeModel::isHideEmptyStavesEnabledChanged);

    // [WHEN] The score turns on stave sharing and hides empty staves
    m_score->style().set(Sid::enableStaveSharing, true);
    m_score->style().set(Sid::hideEmptyStaves, true);
    m_scoreChanges.send(ScoreChanges());

    // [THEN] The panel follows
    EXPECT_TRUE(m_model->isStaveSharingEnabled());
    EXPECT_TRUE(m_model->isHideEmptyStavesEnabled());
    EXPECT_EQ(*hideChanges, 1);
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, OnScoreChanged_CombinedGroupCollapses)
{
    // [GIVEN] An instrument and a shared-staves group, stave sharing off
    addPart(u"Flute");
    addSharedPart(u"Winds");
    createModel(); // Markings (Flute), Flute, Winds

    std::shared_ptr<int> expandedChanges = countEmits(&LayoutPanelTreeModel::expandedChanged);

    // [THEN] The group can't collapse, so it's open
    EXPECT_TRUE(item(2)->isExpanded());

    // [WHEN] The score turns on stave sharing
    m_score->style().set(Sid::enableStaveSharing, true);
    m_scoreChanges.send(ScoreChanges());

    // [THEN] The group is now combined and collapsed, and the panel reports it
    EXPECT_TRUE(sharedPartItem(2)->isCombined());
    EXPECT_FALSE(item(2)->isExpanded());
    EXPECT_EQ(*expandedChanges, 1);
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, OnScoreChanged_RecombinedGroupKeepsExpanded)
{
    // [GIVEN] An instrument and an expanded, combined shared-staves group
    addPart(u"Flute");
    addSharedPart(u"Winds");
    m_score->style().set(Sid::enableStaveSharing, true);
    createModel(); // Markings (Flute), Flute, Winds
    m_model->setExpanded(row(2), true);

    // [WHEN] The score turns stave sharing off and on again
    m_score->style().set(Sid::enableStaveSharing, false);
    m_scoreChanges.send(ScoreChanges());
    m_score->style().set(Sid::enableStaveSharing, true);
    m_scoreChanges.send(ScoreChanges());

    // [THEN] The group is still expanded
    EXPECT_TRUE(item(2)->isExpanded());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, SetupNotationConnections_TextEditingIgnored)
{
    // [GIVEN] An instrument
    addPart(u"Flute");
    createModel();

    // [WHEN] Empty staves are hidden while text is being edited
    m_score->style().set(Sid::hideEmptyStaves, true);

    ScoreChanges changes;
    changes.isTextEditing = true;
    m_scoreChanges.send(changes);

    // [THEN] The panel doesn't follow
    EXPECT_FALSE(m_model->isHideEmptyStavesEnabled());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, SetLayoutPanelVisible_ScoreChanges)
{
    // [GIVEN] An instrument, the panel is hidden
    addPart(u"Flute");
    createModel();
    m_model->setLayoutPanelVisible(false);

    // [WHEN] The score hides empty staves
    m_score->style().set(Sid::hideEmptyStaves, true);
    m_scoreChanges.send(ScoreChanges());

    // [THEN] The hidden panel doesn't follow
    EXPECT_FALSE(m_model->isHideEmptyStavesEnabled());

    // [WHEN] The panel is shown
    m_model->setLayoutPanelVisible(true);

    // [THEN] It catches up
    EXPECT_TRUE(m_model->isHideEmptyStavesEnabled());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, SetLayoutPanelVisible_MarkingsAddedInGroup)
{
    // [GIVEN] Flute, Oboe and Clarinet in a shared-staves group, the panel is hidden
    addPart(u"Flute");
    const Part* winds = addSharedPart(u"Winds");
    const Part* oboe = addPart(u"Oboe");
    const Part* clarinet = addPart(u"Clarinet");

    addToSharedPart(winds, oboe);
    addToSharedPart(winds, clarinet);

    createModel(); // Markings (Flute), Flute, Winds [Oboe, Clarinet]
    m_model->setLayoutPanelVisible(false);

    // [WHEN] The score adds system markings above Clarinet, and the panel is shown
    addSystemObjects(clarinet->staff(0));
    m_scoreChanges.send(ScoreChanges());
    m_model->setLayoutPanelVisible(true);

    // [THEN] The markings row is in the group, above Clarinet
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Winds" }));
    EXPECT_EQ(groups(), (SharedGroups { { "Winds", { "Oboe", "Markings (Clarinet)", "Clarinet" } } }));
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, SetLayoutPanelVisible_MarkingsAddedBelowGroup)
{
    // [GIVEN] Flute, Oboe and Clarinet in a shared-staves group, the panel is hidden
    addPart(u"Flute");
    const Part* winds = addSharedPart(u"Winds");
    const Part* oboe = addPart(u"Oboe");
    const Part* clarinet = addPart(u"Clarinet");

    addToSharedPart(winds, oboe);
    addToSharedPart(winds, clarinet);

    createModel(); // Markings (Flute), Flute, Winds [Oboe, Clarinet]
    m_model->setLayoutPanelVisible(false);

    // [WHEN] The score adds system markings below Clarinet's staff, the bottom one, and the panel is shown
    addSystemObjects(clarinet->staff(0), true);
    m_scoreChanges.send(ScoreChanges());
    m_model->setLayoutPanelVisible(true);

    // [THEN] The markings row is after the group
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Winds", "Markings (Clarinet)" }));
    EXPECT_EQ(groups(), (SharedGroups { { "Winds", { "Oboe", "Clarinet" } } }));
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, OnNotationChanged)
{
    // [GIVEN] An instrument
    addPart(u"Flute");
    createModel(); // Markings (Flute), Flute

    std::shared_ptr<int> addingChanges = countEmits(&LayoutPanelTreeModel::isAddingAvailableChanged);

    // [WHEN] The score is closed
    ON_CALL(*m_session, currentNotation()).WillByDefault(Return(INotationPtr()));
    m_currentNotationChanged.notify();

    // [THEN] The panel is empty and nothing can be added
    EXPECT_EQ(rowCount(), 0);
    EXPECT_TRUE(m_model->isEmpty());
    EXPECT_FALSE(m_model->isAddingAvailable());
    EXPECT_FALSE(m_model->isAddingSystemMarkingsAvailable());
    EXPECT_FALSE(m_model->isMasterScore());
    EXPECT_TRUE(m_model->scoreName().isEmpty());

    // [WHEN] The score is opened again
    ON_CALL(*m_session, currentNotation()).WillByDefault(Return(m_notation));
    m_currentNotationChanged.notify();

    // [THEN] The panel shows it
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute" }));
    EXPECT_TRUE(m_model->isAddingAvailable());
    EXPECT_EQ(*addingChanges, 2);
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, SetupPartsConnections_PartListChanged)
{
    // [GIVEN] An instrument
    addPart(u"Flute");
    createModel(); // Markings (Flute), Flute

    std::shared_ptr<int> resets = countEmits(&QAbstractItemModel::modelReset);

    // [WHEN] The score adds Oboe
    addPart(u"Oboe");
    m_partsNotifier.changed();

    // [THEN] The panel reloads with Oboe
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Flute)", "Flute", "Oboe" }));
    EXPECT_EQ(*resets, 1);
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, SetupPartsConnections_PartChanged)
{
    // [GIVEN] An instrument
    Part* flute = addPart(u"Flute");
    createModel(); // Markings (Flute), Flute

    std::shared_ptr<int> resets = countEmits(&QAbstractItemModel::modelReset);

    // [WHEN] The score renames it
    flute->setLongNameAll(u"Piccolo");
    m_partsNotifier.itemChanged(flute);

    // [THEN] Its row follows without reloading the panel
    EXPECT_EQ(topLevelRows(), (Rows { "Markings (Piccolo)", "Piccolo" }));
    EXPECT_EQ(*resets, 0);
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, SetupStavesConnections_StaffAdded)
{
    // [GIVEN] An instrument with one staff
    Part* flute = addPart(u"Flute");
    createModel(); // Markings (Flute), Flute

    std::shared_ptr<int> resets = countEmits(&QAbstractItemModel::modelReset);

    // [WHEN] The score adds a staff to it
    Staff* staff = Factory::createStaff(flute);
    m_score->appendStaff(staff);
    m_staffNotifiers[flute->id()].itemAdded(staff);

    // [THEN] A staff row is added above the "add staff" row, without reloading the panel
    EXPECT_EQ(childTypes(1), (ItemTypes { ItemType::STAFF, ItemType::STAFF, ItemType::CONTROL_ADD_STAFF }));
    EXPECT_EQ(childItem(1, 1)->id(), staff->id());
    EXPECT_EQ(*resets, 0);

    // [WHEN] The score reports the same staff again
    m_staffNotifiers[flute->id()].itemAdded(staff);

    // [THEN] No row is added
    EXPECT_EQ(m_model->rowCount(row(1)), 3);
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, SetupStavesConnections_StaffRemoved)
{
    // [GIVEN] An instrument with two staves
    const Part* flute = addPart(u"Flute", 2);
    createModel(); // Markings (Flute), Flute

    std::shared_ptr<int> resets = countEmits(&QAbstractItemModel::modelReset);

    // [WHEN] The score removes the second staff
    m_staffNotifiers[flute->id()].itemRemoved(flute->staff(1));

    // [THEN] Its row is gone, without reloading the panel
    EXPECT_EQ(childTypes(1), (ItemTypes { ItemType::STAFF, ItemType::CONTROL_ADD_STAFF }));
    EXPECT_EQ(childItem(1, 0)->id(), flute->staff(0)->id());
    EXPECT_EQ(*resets, 0);
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, SetupStavesConnections_StaffChanged)
{
    // [GIVEN] An instrument with a visible staff
    const Part* flute = addPart(u"Flute");
    createModel(); // Markings (Flute), Flute
    ASSERT_TRUE(childItem(1, 0)->isVisible());

    // [WHEN] The score hides the staff
    flute->staff(0)->setVisible(false);
    m_staffNotifiers[flute->id()].itemChanged(flute->staff(0));

    // [THEN] Its row follows
    EXPECT_FALSE(childItem(1, 0)->isVisible());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, SetupExcerptNameConnection)
{
    // [GIVEN] A part score
    addPart(u"Flute");
    m_score->setExcerpt(&m_excerpt);
    createModel();

    std::shared_ptr<int> scoreChanges = countEmits(&LayoutPanelTreeModel::scoreChanged);

    // [WHEN] The part score is renamed
    m_excerpt.setName(u"Flute");

    // [THEN] The panel's score name is updated
    EXPECT_EQ(*scoreChanges, 1);

    m_score->setExcerpt(nullptr);
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, SetupPartsConnections_SharedPartsChanged)
{
    // [GIVEN] An instrument, stave sharing off
    addPart(u"Flute");
    createModel();

    // [WHEN] The score turns on stave sharing
    m_score->style().set(Sid::enableStaveSharing, true);
    m_sharedPartsChanged.notify();

    // [THEN] The panel follows
    EXPECT_TRUE(m_model->isStaveSharingEnabled());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, ToggleHideEmptyStaves)
{
    // [GIVEN] An instrument, empty staves shown
    addPart(u"Flute");
    createModel();

    // [THEN] The style is changed in one undoable step
    {
        InSequence seq;
        EXPECT_CALL(*m_undoStack, prepareChanges(_));
        EXPECT_CALL(*m_style, setStyleValue(StyleId::hideEmptyStaves, _));
        EXPECT_CALL(*m_undoStack, commitChanges());
    }

    // [WHEN] Empty staves are hidden
    m_model->toggleHideEmptyStaves(true);

    // [THEN] The panel follows
    EXPECT_TRUE(m_model->isHideEmptyStavesEnabled());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, ToggleHideEmptyStaves_Unchanged)
{
    // [GIVEN] An instrument, empty staves shown
    addPart(u"Flute");
    createModel();

    // [THEN] Nothing changes
    EXPECT_CALL(*m_undoStack, prepareChanges(_)).Times(0);
    EXPECT_CALL(*m_style, setStyleValue(_, _)).Times(0);

    // [WHEN] Empty staves are shown
    m_model->toggleHideEmptyStaves(false);
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, ToggleStaveSharing)
{
    // [GIVEN] An instrument, stave sharing off
    addPart(u"Flute");
    createModel();

    // [THEN] The score turns on stave sharing
    EXPECT_CALL(*m_parts, toggleStaveSharing(true)).WillOnce(InvokeWithoutArgs([this]() {
        m_score->style().set(Sid::enableStaveSharing, true);
    }));

    // [WHEN] Stave sharing is turned on
    m_model->toggleStaveSharing(true);

    // [THEN] The panel follows
    EXPECT_TRUE(m_model->isStaveSharingEnabled());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, ChangeVisibilityOfSelectedRows)
{
    // [GIVEN] Three instruments, Flute and Oboe selected
    const Part* flute = addPart(u"Flute");
    const Part* oboe = addPart(u"Oboe");
    const Part* clarinet = addPart(u"Clarinet");
    createModel(); // Markings (Flute), Flute, Oboe, Clarinet
    selectRows({ row(1), row(2) });

    std::shared_ptr<int> resets = countEmits(&QAbstractItemModel::modelReset);

    // [THEN] Flute and Oboe are hidden, and the score reports changed instruments meanwhile
    EXPECT_CALL(*m_parts, setPartVisible(flute->id(), false)).WillOnce(InvokeWithoutArgs([this]() {
        m_partsNotifier.changed();
    }));
    EXPECT_CALL(*m_parts, setPartVisible(oboe->id(), false));
    EXPECT_CALL(*m_parts, setPartVisible(clarinet->id(), _)).Times(0);

    // [WHEN] The selected rows are hidden
    m_model->changeVisibilityOfSelectedRows(false);

    // [THEN] The panel keeps its rows
    EXPECT_FALSE(item(1)->isVisible());
    EXPECT_FALSE(item(2)->isVisible());
    EXPECT_TRUE(item(3)->isVisible());
    EXPECT_EQ(*resets, 0);
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, SetSelectedSharedGroupsCombined)
{
    // [GIVEN] An instrument and a shared-staves group that isn't combined, the group selected
    addPart(u"Flute");
    const Part* winds = addSharedPart(u"Winds");
    Part* sharedPart = m_score->partById(winds->id());
    sharedPart->setProperty(Pid::SHARED_PART_ENABLED, false);
    m_score->style().set(Sid::enableStaveSharing, true);
    createModel(); // Markings (Flute), Flute, Winds
    m_model->selectRow(row(2));

    std::shared_ptr<int> resets = countEmits(&QAbstractItemModel::modelReset);

    // [THEN] The group is combined, and the score reports changed instruments meanwhile
    EXPECT_CALL(*m_parts, setSharedPartEnabled(winds->id(), true)).WillOnce(InvokeWithoutArgs([this, sharedPart]() {
        sharedPart->setProperty(Pid::SHARED_PART_ENABLED, true);
        m_scoreChanges.send(ScoreChanges());
        m_partsNotifier.changed();
    }));

    // [WHEN] The selected groups are combined
    m_model->setSelectedSharedGroupsCombined(true);

    // [THEN] The panel keeps its rows, and the group row follows the score
    EXPECT_TRUE(sharedPartItem(2)->isCombined());
    EXPECT_EQ(*resets, 0);
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, SetExpanded_KeptOnReload)
{
    // [GIVEN] Two instruments and a combined shared-staves group, all collapsed
    addPart(u"Flute");
    addPart(u"Oboe");
    const Part* winds = addSharedPart(u"Winds");
    const Part* clarinet = addPart(u"Clarinet");
    addToSharedPart(winds, clarinet);
    m_score->style().set(Sid::enableStaveSharing, true);
    createModel(); // Markings (Flute), Flute, Oboe, Winds [Clarinet]

    EXPECT_FALSE(item(1)->isExpanded());
    EXPECT_FALSE(item(3)->isExpanded());

    // [WHEN] Flute and the group are expanded
    m_model->setExpanded(row(1), true);
    m_model->setExpanded(row(3), true);

    // [THEN] Both are open
    EXPECT_TRUE(item(1)->isExpanded());
    EXPECT_TRUE(item(3)->isExpanded());

    std::vector<int> reportedRows;
    QObject::connect(m_model, &LayoutPanelTreeModel::expandedChanged, m_model, [&reportedRows](const QModelIndex& index) {
        reportedRows.push_back(index.row());
    });

    // [WHEN] The panel reloads
    m_partsNotifier.changed();

    // [THEN] Both are still open, and Oboe is still collapsed
    EXPECT_TRUE(item(1)->isExpanded());
    EXPECT_FALSE(item(2)->isExpanded());
    EXPECT_TRUE(item(3)->isExpanded());

    // [THEN] Only they are reported, so that the view shows their rows again
    EXPECT_EQ(reportedRows, (std::vector<int> { 1, 3 }));
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, SetExpanded_NotExpandable)
{
    // [GIVEN] An instrument and a shared-staves group that isn't combined
    addPart(u"Flute");
    addSharedPart(u"Winds");
    createModel(); // Markings (Flute), Flute, Winds

    // [WHEN] The group is collapsed
    m_model->setExpanded(row(2), false);

    // [THEN] It stays open
    EXPECT_TRUE(item(2)->isExpanded());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, SetAllExpanded)
{
    // [GIVEN] An instrument and two combined shared-staves groups
    addPart(u"Flute");
    addSharedPart(u"Winds");
    addSharedPart(u"Reeds");
    m_score->style().set(Sid::enableStaveSharing, true);
    createModel(); // Markings (Flute), Flute, Winds, Reeds

    // [WHEN] Everything is expanded
    m_model->setAllExpanded(true);

    // [THEN] The instrument and both groups are open
    EXPECT_TRUE(item(1)->isExpanded());
    EXPECT_TRUE(item(2)->isExpanded());
    EXPECT_TRUE(item(3)->isExpanded());

    // [WHEN] Everything is collapsed
    m_model->setAllExpanded(false);

    // [THEN] All three are collapsed
    EXPECT_FALSE(item(1)->isExpanded());
    EXPECT_FALSE(item(2)->isExpanded());
    EXPECT_FALSE(item(3)->isExpanded());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, RestoreNavigation_AfterExpanding)
{
    // [GIVEN] An instrument, and keyboard focus on a control
    addPart(u"Flute");
    createModel(); // Markings (Flute), Flute
    focusNavigationControl({ 2, 1 });

    // [WHEN] The instrument is expanded
    m_model->setExpanded(row(1), true);

    // [THEN] The control is focused again once the view is relaid out
    EXPECT_CALL(*m_navigation, requestActivateByIndex("Section", "Panel", m_focusedControlIndex)).Times(1);
    m_model->restoreNavigation();

    Mock::VerifyAndClearExpectations(m_navigation.get());

    // [THEN] Only once
    EXPECT_CALL(*m_navigation, requestActivateByIndex(_, _, _)).Times(0);
    m_model->restoreNavigation();
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, RestoreNavigation_NothingChanged)
{
    // [GIVEN] An expanded instrument, and keyboard focus on a control
    addPart(u"Flute");
    createModel(); // Markings (Flute), Flute
    m_model->setExpanded(row(1), true);
    focusNavigationControl({ 2, 1 });

    // [WHEN] The instrument is expanded again
    m_model->setExpanded(row(1), true);

    // [THEN] There's nothing to bring back
    EXPECT_CALL(*m_navigation, requestActivateByIndex(_, _, _)).Times(0);
    m_model->restoreNavigation();
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, RestoreNavigation_AfterExpandingAll)
{
    // [GIVEN] An instrument, and keyboard focus on a control, e.g. in the menu
    addPart(u"Flute");
    createModel(); // Markings (Flute), Flute
    focusNavigationControl({ 2, 1 });

    // [WHEN] Everything is expanded
    m_model->setAllExpanded(true);

    // [THEN] There's nothing to bring back: no row's own control was used
    EXPECT_CALL(*m_navigation, requestActivateByIndex(_, _, _)).Times(0);
    m_model->restoreNavigation();
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, AddInstruments)
{
    // [GIVEN] An instrument
    addPart(u"Flute");
    createModel();

    // [THEN] The instruments dialog is requested
    EXPECT_CALL(*m_dispatcher, dispatch(Field(&muse::rcommand::Request::command, INSTRUMENTS_SELECT_COMMAND), _))
    .WillOnce([](const muse::rcommand::Request& request, bool) {
        return async::make_promise<muse::rcommand::Response>([request](auto resolve) {
            return resolve(muse::rcommand::make_response(request, make_ok()));
        });
    });

    // [WHEN] Instruments are added
    m_model->addInstruments();
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, AddInstrumentsKeyboardShortcut)
{
    // [GIVEN] The instruments dialog has two shortcuts
    muse::shortcuts::Shortcut shortcut;
    shortcut.sequences = { "I", "Shift+I" };
    ON_CALL(*m_shortcuts, shortcut(INSTRUMENTS_SELECT_COMMAND)).WillByDefault(ReturnRef(shortcut));

    addPart(u"Flute");

    createModel();

    // [THEN] The panel shows the first one
    EXPECT_EQ(m_model->addInstrumentsKeyboardShortcut(), QString("I"));

    // [WHEN] The shortcuts are removed
    std::shared_ptr<int> shortcutChanges = countEmits(&LayoutPanelTreeModel::addInstrumentsKeyboardShortcutChanged);
    shortcut.sequences.clear();
    m_shortcutsChanged.notify();

    // [THEN] The panel shows none
    EXPECT_EQ(*shortcutChanges, 1);
    EXPECT_TRUE(m_model->addInstrumentsKeyboardShortcut().isEmpty());
}

TEST_F(InstrumentsScene_LayoutPanelTreeModelTests, UngroupSharedGroup)
{
    // [GIVEN] An instrument and a shared-staves group
    addPart(u"Flute");
    const Part* winds = addSharedPart(u"Winds");
    createModel();

    // [THEN] The group is removed from the main score
    EXPECT_CALL(*m_masterParts, ungroupSharedPart(winds->id())).Times(1);

    // [WHEN] The group is ungrouped
    m_model->ungroupSharedGroup(winds->id().toQString());
}
