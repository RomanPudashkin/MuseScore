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

#pragma once

#include <gmock/gmock.h>

#include <algorithm>

#include <QCoreApplication>
#include <QItemSelectionModel>

#include "async/changednotify.h"
#include "async/notifylist.h"
#include "async/processevents.h"
#include "async/promise.h"

#include "engraving/compat/scoreaccess.h"
#include "engraving/dom/excerpt.h"
#include "engraving/dom/factory.h"
#include "engraving/dom/masterscore.h"
#include "engraving/dom/part.h"
#include "engraving/dom/sharedpart.h"
#include "engraving/dom/staff.h"
#include "engraving/dom/text.h"
#include "engraving/editing/editstavesharing.h"

#include "instrumentsscene/instrumentscommands.h"
#include "instrumentsscene/qml/MuseScore/InstrumentsScene/internal/layoutpaneltreemodel.h"
#include "instrumentsscene/qml/MuseScore/InstrumentsScene/internal/parttreeitem.h"
#include "instrumentsscene/qml/MuseScore/InstrumentsScene/internal/sharedparttreeitem.h"

#include "interactive/tests/mocks/interactivemock.h"
#include "notation/tests/mocks/excerptnotationmock.h"
#include "notation/tests/mocks/masternotationmock.h"
#include "notation/tests/mocks/notationelementsmock.h"
#include "notation/tests/mocks/notationinteractionmock.h"
#include "notation/tests/mocks/notationmock.h"
#include "notation/tests/mocks/notationpartsmock.h"
#include "notation/tests/mocks/notationselectionmock.h"
#include "notation/tests/mocks/notationstylemock.h"
#include "notation/tests/mocks/notationundostackmock.h"
#include "project/tests/mocks/projectsessionmock.h"
#include "rcommand/tests/mocks/commanddispatchermock.h"
#include "shortcuts_v2/tests/mocks/commandshortcutsregistermock.h"
#include "ui/tests/mocks/navigationmocks.h"

#include "instrumentsscene/qml/MuseScore/InstrumentsScene/tests/layoutpaneltestutils.h"

using namespace ::testing;
using namespace mu::instrumentsscene;
using namespace mu::notation;
using namespace mu::engraving;
using namespace muse;

using ItemType = LayoutPanelItemType::ItemType;
using ItemTypes = std::vector<ItemType>;
using ItemsRemoval = INotationParts::ItemsRemoval;

namespace mu::instrumentsscene {
class InstrumentsScene_LayoutPanelTreeModelTests : public ::testing::Test
{
protected:
    void SetUp() override;
    void TearDown() override;
    Part* addPart(const String& name, size_t staffCount = 1);

    //! Shown as a shared-staves group row
    const Part* addSharedPart(const String& name);
    void addToSharedPart(const Part* sharedPart, const Part* part);
    void addSystemObjects(Staff* staff, bool belowBottomStaff = false);
    void removeSystemObjects(Staff* staff);

    //! A text on the staff, or without a staff for nullptr
    EngravingItem* addTextElement(const Staff* staff);
    void addExcerpt();

    //! The panel shows a part score with these instruments, in this order
    void showPartScore(const std::vector<const Part*>& parts);

    //! Keyboard focus on the control at the index of the "Section" section's "Panel" panel
    void focusNavigationControl(const muse::ui::INavigation::Index& index);

    //! Same as QML: classBegin() runs init(), which loads the current notation
    void createModel();
    QModelIndex row(int r) const;
    QModelIndex childRow(int parentRow, int r) const;
    QModelIndex childRow(const QModelIndex& parentIndex, int r) const;
    AbstractLayoutPanelTreeItem* itemAt(const QModelIndex& index) const;
    AbstractLayoutPanelTreeItem* item(int r) const;
    SharedPartTreeItem* sharedPartItem(int r) const;
    AbstractLayoutPanelTreeItem* childItem(int parentRow, int r) const;
    int rowCount() const;

    //! Same as the dragged card entering a row, once the panel handles it
    void dragEnter(const QModelIndex& index, LayoutPanelItemType::DropPosition position);

    //! Same as the dragged card leaving a row, once the panel handles it
    void dragLeave(const QModelIndex& index);

    //! Same as Shift/Ctrl+click in the panel
    void selectRows(const QModelIndexList& indexes);
    static async::Promise<IInteractive::Result> dialogResult(IInteractive::Button button);

    template<typename Signal>
    std::shared_ptr<int> countEmits(Signal signal)
    {
        std::shared_ptr<int> count = std::make_shared<int>(0);
        QObject::connect(m_model, signal, m_model, [count]() {
            ++(*count);
        });

        return count;
    }

    //! The titles in the selected rows' right-click menu
    QStringList rowContextMenuTitles() const;

    //! The ids in the right-click menu's "Move to shared stave group" submenu
    QStringList moveToGroupMenuIds() const;

    //! The titles in the "Move to shared stave group" submenu; an empty one is a separator
    QStringList moveToGroupMenuTitles() const;
    QVariantList moveToGroupSubmenu() const;
    static QString moveToGroupMenuId(const Part* sharedPart);

    //! E.g. "Markings (Flute)", "Flute", "Winds": a group's rows are in groups()
    Rows topLevelRows() const;
    SharedGroups groups() const;
    ItemTypes childTypes(int parentRow) const;
    static ItemTypes childTypes(const AbstractLayoutPanelTreeItem* parent);

    MasterScore* m_score = nullptr;
    LayoutPanelTreeModel* m_model = nullptr;

    //! The parts of the score the panel shows, and of the main score
    std::shared_ptr<NotationPartsMock> m_parts;
    std::shared_ptr<NotationPartsMock> m_masterParts;

    std::shared_ptr<mu::project::ProjectSessionMock> m_session;
    std::shared_ptr<MasterNotationMock> m_masterNotation;
    std::shared_ptr<NotationMock> m_notation;
    std::shared_ptr<NotationInteractionMock> m_interaction;
    std::shared_ptr<NotationSelectionMock> m_selection;
    std::shared_ptr<NotationUndoStackMock> m_undoStack;
    std::shared_ptr<NotationStyleMock> m_style;
    std::shared_ptr<NotationElementsMock> m_elements;
    std::shared_ptr<InteractiveMock> m_interactive;
    std::shared_ptr<muse::rcommand::CommandDispatcherMock> m_dispatcher;
    std::shared_ptr<muse::shortcuts::CommandShortcutsRegisterMock> m_shortcuts;
    std::shared_ptr<muse::ui::NavigationControllerMock> m_navigation;
    NiceMock<muse::ui::NavigationSectionMock> m_navigationSection;
    NiceMock<muse::ui::NavigationPanelMock> m_navigationPanel;
    NiceMock<muse::ui::NavigationControlMock> m_navigationControl;
    muse::ui::INavigation::Index m_focusedControlIndex;

    async::ChangedNotifier<const Part*> m_partsNotifier;
    std::map<ID, async::ChangedNotifier<const Staff*> > m_staffNotifiers;

    async::Notification m_masterNotationChanged;
    async::Notification m_currentNotationChanged;
    async::Notification m_selectionChanged;
    async::Notification m_systemObjectStavesChanged;
    async::Notification m_sharedPartsChanged;
    async::Notification m_shortcutsChanged;
    async::Channel<ScoreChanges> m_scoreChanges;

    std::vector<EngravingItem*> m_selectedElements;
    std::vector<Staff*> m_systemObjectStaves;
    ExcerptNotationList m_excerpts;
    Excerpt m_excerpt;

private:
    void setUpScoreParts(NotationPartsMock& parts);
    void syncSystemObjectStaves();
    QList<AbstractLayoutPanelTreeItem*> topLevelItems() const;

    std::vector<EngravingItem*> m_textElements;
};
}
