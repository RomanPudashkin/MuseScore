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

namespace mu::instrumentsscene {
void InstrumentsScene_LayoutPanelTreeModelTests::SetUp()
{
    m_score = compat::ScoreAccess::createMasterScore(nullptr);

    m_session = std::make_shared<NiceMock<mu::project::ProjectSessionMock> >();
    m_masterNotation = std::make_shared<NiceMock<MasterNotationMock> >();
    m_notation = std::make_shared<NiceMock<NotationMock> >();
    m_parts = std::make_shared<NiceMock<NotationPartsMock> >();
    m_masterParts = std::make_shared<NiceMock<NotationPartsMock> >();
    m_interaction = std::make_shared<NiceMock<NotationInteractionMock> >();
    m_selection = std::make_shared<NiceMock<NotationSelectionMock> >();
    m_undoStack = std::make_shared<NiceMock<NotationUndoStackMock> >();
    m_style = std::make_shared<NiceMock<NotationStyleMock> >();
    m_elements = std::make_shared<NiceMock<NotationElementsMock> >();
    m_interactive = std::make_shared<NiceMock<InteractiveMock> >();
    m_dispatcher = std::make_shared<NiceMock<muse::rcommand::CommandDispatcherMock> >();
    m_shortcuts = std::make_shared<NiceMock<muse::shortcuts::CommandShortcutsRegisterMock> >();
    m_navigation = std::make_shared<NiceMock<muse::ui::NavigationControllerMock> >();

    ON_CALL(*m_session, masterNotation()).WillByDefault(Return(m_masterNotation));
    ON_CALL(*m_session, masterNotationChanged()).WillByDefault(Return(m_masterNotationChanged));
    ON_CALL(*m_session, currentNotation()).WillByDefault(Return(m_notation));
    ON_CALL(*m_session, currentNotationChanged()).WillByDefault(Return(m_currentNotationChanged));

    ON_CALL(*m_masterNotation, notation()).WillByDefault(Return(m_notation));
    ON_CALL(*m_masterNotation, parts()).WillByDefault(Return(m_masterParts));
    ON_CALL(*m_masterNotation, excerpts()).WillByDefault(ReturnRef(m_excerpts));

    ON_CALL(*m_notation, isMaster()).WillByDefault(Return(true));
    ON_CALL(*m_notation, name()).WillByDefault(Return(muse::String(u"Score")));
    ON_CALL(*m_notation, parts()).WillByDefault(Return(m_parts));
    ON_CALL(*m_notation, interaction()).WillByDefault(Return(m_interaction));
    ON_CALL(*m_notation, undoStack()).WillByDefault(Return(m_undoStack));
    ON_CALL(*m_notation, style()).WillByDefault(Return(m_style));
    ON_CALL(*m_notation, elements()).WillByDefault(Return(m_elements));

    ON_CALL(*m_elements, msScore()).WillByDefault(Return(m_score));

    ON_CALL(*m_interaction, selection()).WillByDefault(Return(m_selection));
    ON_CALL(*m_interaction, selectionChanged()).WillByDefault(Return(m_selectionChanged));
    ON_CALL(*m_selection, elements()).WillByDefault(ReturnRef(m_selectedElements));

    ON_CALL(*m_undoStack, changesChannel()).WillByDefault(Return(m_scoreChanges));

    ON_CALL(*m_style, styleValue(_)).WillByDefault(Invoke([this](const StyleId& styleId) -> const PropertyValue& {
        return m_score->style().styleV(styleId);
    }));
    ON_CALL(*m_style, setStyleValue(_, _)).WillByDefault(Invoke([this](const StyleId& styleId, const PropertyValue& value) {
        m_score->style().set(styleId, value);
    }));

    setUpScoreParts(*m_parts);
    setUpScoreParts(*m_masterParts);

    ON_CALL(*m_parts, systemObjectStaves()).WillByDefault(ReturnRef(m_systemObjectStaves));
    ON_CALL(*m_parts, systemObjectStavesChanged()).WillByDefault(Return(m_systemObjectStavesChanged));
    ON_CALL(*m_parts, sharedPartsChanged()).WillByDefault(Return(m_sharedPartsChanged));

    ON_CALL(*m_shortcuts, shortcutsChanged()).WillByDefault(Return(m_shortcutsChanged));
}

void InstrumentsScene_LayoutPanelTreeModelTests::TearDown()
{
    delete m_model;

    for (EngravingItem* item : m_textElements) {
        delete item;
    }

    delete m_score;
}

Part* InstrumentsScene_LayoutPanelTreeModelTests::addPart(const String& name, size_t staffCount)
{
    Part* part = new Part(m_score);
    part->setLongNameAll(name);
    m_score->appendPart(part);

    for (size_t i = 0; i < staffCount; ++i) {
        m_score->appendStaff(Factory::createStaff(part));
    }

    return part;
}

const Part* InstrumentsScene_LayoutPanelTreeModelTests::addSharedPart(const String& name)
{
    SharedPart* part = new SharedPart(m_score);
    part->setLongNameAll(name);
    m_score->appendPart(part);
    m_score->appendStaff(Factory::createStaff(part));

    return part;
}

void InstrumentsScene_LayoutPanelTreeModelTests::addToSharedPart(const Part* sharedPart, const Part* part)
{
    toSharedPart(m_score->partById(sharedPart->id()))->addOriginPart(m_score->partById(part->id()));
}

void InstrumentsScene_LayoutPanelTreeModelTests::addSystemObjects(Staff* staff, bool belowBottomStaff)
{
    m_score->addSystemObjectStaff(staff);
    if (belowBottomStaff) {
        m_score->style().set(Sid::systemObjectsBelowBottomStaff, true);
    }

    syncSystemObjectStaves();
}

void InstrumentsScene_LayoutPanelTreeModelTests::removeSystemObjects(Staff* staff)
{
    m_score->removeSystemObjectStaff(staff);
    syncSystemObjectStaves();
}

EngravingItem* InstrumentsScene_LayoutPanelTreeModelTests::addTextElement(const Staff* staff)
{
    Text* text = Factory::createText(m_score->dummy(), TextStyleType::DEFAULT, false);
    text->setTrack(staff ? staff->idx() * VOICES : muse::nidx);
    m_textElements.push_back(text);

    return text;
}

void InstrumentsScene_LayoutPanelTreeModelTests::addExcerpt()
{
    m_excerpts.push_back(std::make_shared<NiceMock<ExcerptNotationMock> >());
}

void InstrumentsScene_LayoutPanelTreeModelTests::showPartScore(const std::vector<const Part*>& parts)
{
    auto contains = [parts](const ID& partId) {
        return std::any_of(parts.begin(), parts.end(), [&partId](const Part* part) {
            return part->id() == partId;
        });
    };

    ON_CALL(*m_notation, isMaster()).WillByDefault(Return(false));

    ON_CALL(*m_parts, partList()).WillByDefault(Invoke([this, parts]() {
        return async::NotifyList<const Part*>(parts, m_partsNotifier.notify());
    }));

    ON_CALL(*m_parts, part(_)).WillByDefault(Invoke([this, contains](const ID& partId) -> const Part* {
        return contains(partId) ? m_score->partById(partId) : nullptr;
    }));

    ON_CALL(*m_parts, partExists(_)).WillByDefault(Invoke(contains));
}

void InstrumentsScene_LayoutPanelTreeModelTests::focusNavigationControl(const muse::ui::INavigation::Index& index)
{
    m_focusedControlIndex = index;

    ON_CALL(m_navigationSection, name()).WillByDefault(Return(QString("Section")));
    ON_CALL(m_navigationPanel, name()).WillByDefault(Return(QString("Panel")));
    ON_CALL(m_navigationPanel, section()).WillByDefault(Return(&m_navigationSection));
    ON_CALL(m_navigationControl, panel()).WillByDefault(Return(&m_navigationPanel));
    ON_CALL(m_navigationControl, index()).WillByDefault(ReturnRef(m_focusedControlIndex));
    ON_CALL(*m_navigation, activeControl()).WillByDefault(Return(&m_navigationControl));
}

void InstrumentsScene_LayoutPanelTreeModelTests::createModel()
{
    syncSystemObjectStaves();

    m_model = new LayoutPanelTreeModel();
    m_model->context.set(m_session);
    m_model->interactive.set(m_interactive);
    m_model->commandDispatcher.set(m_dispatcher);
    m_model->commandShortcutsRegister.set(m_shortcuts);
    m_model->navigationController.set(m_navigation);

    static_cast<QQmlParserStatus*>(m_model)->classBegin();
}

QModelIndex InstrumentsScene_LayoutPanelTreeModelTests::row(int r) const
{
    return m_model->index(r, 0, QModelIndex());
}

QModelIndex InstrumentsScene_LayoutPanelTreeModelTests::childRow(int parentRow, int r) const
{
    return childRow(row(parentRow), r);
}

QModelIndex InstrumentsScene_LayoutPanelTreeModelTests::childRow(const QModelIndex& parentIndex, int r) const
{
    return m_model->index(r, 0, parentIndex);
}

AbstractLayoutPanelTreeItem* InstrumentsScene_LayoutPanelTreeModelTests::itemAt(const QModelIndex& index) const
{
    const int itemRole = m_model->roleNames().key("item");
    return m_model->data(index, itemRole).value<AbstractLayoutPanelTreeItem*>();
}

AbstractLayoutPanelTreeItem* InstrumentsScene_LayoutPanelTreeModelTests::item(int r) const
{
    return itemAt(row(r));
}

SharedPartTreeItem* InstrumentsScene_LayoutPanelTreeModelTests::sharedPartItem(int r) const
{
    return qobject_cast<SharedPartTreeItem*>(item(r));
}

AbstractLayoutPanelTreeItem* InstrumentsScene_LayoutPanelTreeModelTests::childItem(int parentRow, int r) const
{
    return itemAt(childRow(parentRow, r));
}

int InstrumentsScene_LayoutPanelTreeModelTests::rowCount() const
{
    return m_model->rowCount(QModelIndex());
}

void InstrumentsScene_LayoutPanelTreeModelTests::dragEnter(const QModelIndex& index, LayoutPanelItemType::DropPosition position)
{
    m_model->dragEnter(index, position);
    QCoreApplication::processEvents();
}

void InstrumentsScene_LayoutPanelTreeModelTests::dragLeave(const QModelIndex& index)
{
    m_model->dragLeave(index);
    QCoreApplication::processEvents();
}

void InstrumentsScene_LayoutPanelTreeModelTests::selectRows(const QModelIndexList& indexes)
{
    QItemSelection selection;
    selection.reserve(indexes.size());

    for (const QModelIndex& index : indexes) {
        selection.select(index, index);
    }

    m_model->findChild<QItemSelectionModel*>()->select(selection, QItemSelectionModel::ClearAndSelect);
}

async::Promise<IInteractive::Result> InstrumentsScene_LayoutPanelTreeModelTests::dialogResult(IInteractive::Button button)
{
    return async::make_promise<IInteractive::Result>([button](auto resolve) {
        return resolve(IInteractive::Result(static_cast<int>(button)));
    });
}

QStringList InstrumentsScene_LayoutPanelTreeModelTests::rowContextMenuTitles() const
{
    QStringList titles;
    for (const QVariant& menuItem : m_model->rowContextMenuItems()) {
        titles << menuItem.toMap().value("title").toString();
    }

    return titles;
}

QStringList InstrumentsScene_LayoutPanelTreeModelTests::moveToGroupMenuIds() const
{
    QStringList ids;
    for (const QVariant& subitem : moveToGroupSubmenu()) {
        const QString id = subitem.toMap().value("id").toString();
        if (id.startsWith(QString("move-to-group:"))) {
            ids << id;
        }
    }

    return ids;
}

QStringList InstrumentsScene_LayoutPanelTreeModelTests::moveToGroupMenuTitles() const
{
    QStringList titles;
    for (const QVariant& subitem : moveToGroupSubmenu()) {
        titles << subitem.toMap().value("title").toString();
    }

    return titles;
}

QVariantList InstrumentsScene_LayoutPanelTreeModelTests::moveToGroupSubmenu() const
{
    for (const QVariant& menuItem : m_model->rowContextMenuItems()) {
        const QVariantMap item = menuItem.toMap();
        if (item.contains("subitems")) {
            return item.value("subitems").toList();
        }
    }

    return {};
}

QString InstrumentsScene_LayoutPanelTreeModelTests::moveToGroupMenuId(const Part* sharedPart)
{
    return QString("move-to-group:") + sharedPart->id().toQString();
}

Rows InstrumentsScene_LayoutPanelTreeModelTests::topLevelRows() const
{
    return rowNames(topLevelItems());
}

SharedGroups InstrumentsScene_LayoutPanelTreeModelTests::groups() const
{
    return groupRows(topLevelItems());
}

ItemTypes InstrumentsScene_LayoutPanelTreeModelTests::childTypes(int parentRow) const
{
    return childTypes(item(parentRow));
}

ItemTypes InstrumentsScene_LayoutPanelTreeModelTests::childTypes(const AbstractLayoutPanelTreeItem* parent)
{
    const QList<AbstractLayoutPanelTreeItem*>& children = parent->childItems();

    ItemTypes types;
    types.reserve(children.size());

    for (const AbstractLayoutPanelTreeItem* child : children) {
        types.push_back(child->type());
    }

    return types;
}

void InstrumentsScene_LayoutPanelTreeModelTests::setUpScoreParts(NotationPartsMock& parts)
{
    ON_CALL(parts, partList()).WillByDefault(Invoke([this]() {
        const std::vector<const Part*> list(m_score->parts().begin(), m_score->parts().end());
        return async::NotifyList<const Part*>(list, m_partsNotifier.notify());
    }));

    ON_CALL(parts, staffList(_)).WillByDefault(Invoke([this](const ID& partId) {
        std::vector<const Staff*> staves;
        if (const Part* part = m_score->partById(partId)) {
            staves.assign(part->staves().begin(), part->staves().end());
        }

        return async::NotifyList<const Staff*>(staves, m_staffNotifiers[partId].notify());
    }));

    ON_CALL(parts, part(_)).WillByDefault(Invoke([this](const ID& partId) {
        return m_score->partById(partId);
    }));

    ON_CALL(parts, partExists(_)).WillByDefault(Invoke([this](const ID& partId) {
        return m_score->partById(partId) != nullptr;
    }));

    ON_CALL(parts, staff(_)).WillByDefault(Invoke([this](const ID& staffId) {
        return m_score->staffById(staffId);
    }));

    ON_CALL(parts, canShareStaves(_)).WillByDefault(Invoke([](const Part* part) {
        return EditStaveSharing::canShareStaves(part);
    }));
}

void InstrumentsScene_LayoutPanelTreeModelTests::syncSystemObjectStaves()
{
    m_systemObjectStaves = m_score->systemObjectStavesWithTopStaff();
}

QList<AbstractLayoutPanelTreeItem*> InstrumentsScene_LayoutPanelTreeModelTests::topLevelItems() const
{
    QList<AbstractLayoutPanelTreeItem*> items;
    for (int r = 0; r < rowCount(); ++r) {
        items << item(r);
    }

    return items;
}
}
