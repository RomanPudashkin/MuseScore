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

#include <gtest/gtest.h>

#include "stavesharingtests.h"

using namespace mu::engraving;

TEST_F(Engraving_StaveSharingTests, CreateSharedPart)
{
    // [GIVEN] Two flutes, not in a shared part
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + "staveSharing_00.mscx");
    ASSERT_TRUE(score);

    Part* flute1 = score->parts().at(0);
    Part* flute2 = score->parts().at(1);

    // [WHEN] A shared part is created for both flutes
    SharedPart* sharedPart = nullptr;
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Create shared part"), [&](Transaction& tx) {
        sharedPart = EditStaveSharing::createSharedPart(tx, { flute1, flute2 });
    });

    // [THEN] It's right before the first flute, with one staff per flute, and both flutes are in it
    ASSERT_TRUE(sharedPart);
    EXPECT_EQ(score->parts().at(0), sharedPart);
    EXPECT_EQ(score->parts().at(1), flute1);
    EXPECT_EQ(score->parts().at(2), flute2);
    EXPECT_EQ(sharedPart->nstaves(), 2);
    EXPECT_TRUE(checkSharedPartExist(sharedPart, { flute1, flute2 }));

    // [WHEN] It's undone
    score->undoRedo(true, nullptr);

    // [THEN] The shared part is gone
    SharedPart* foundSharedPart = nullptr;
    std::vector<Part*> originParts;
    collectSharedAndOriginParts(score, &foundSharedPart, originParts);
    EXPECT_TRUE(checkSharedPartNotExist(foundSharedPart, originParts));

    delete score;
}

TEST_F(Engraving_StaveSharingTests, ChangeSharedParts_Join)
{
    // [GIVEN] A shared part with the first flute
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + "staveSharing_00.mscx");
    ASSERT_TRUE(score);

    Part* flute1 = score->parts().at(0);
    Part* flute2 = score->parts().at(1);

    SharedPart* sharedPart = nullptr;
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Create shared part"), [&](Transaction& tx) {
        sharedPart = EditStaveSharing::createSharedPart(tx, { flute1 });
    });
    ASSERT_TRUE(sharedPart);

    ElementTypeSet changedTypes;
    score->changesChannel().onReceive(this, [&changedTypes](const ScoreChanges& changes) {
        changedTypes = changes.changedTypes;
    });

    // [WHEN] The second flute is added to it
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Add to shared part"), [&](Transaction& tx) {
        EditStaveSharing::changeSharedParts(tx, score, SharedPartsChange().join({ flute2 }, sharedPart));
    });

    // [THEN] Both flutes are in it, one staff each, and the changes include the shared part and the flute
    EXPECT_TRUE(checkSharedPartExist(sharedPart, { flute1, flute2 }));
    EXPECT_EQ(sharedPart->nstaves(), 2);
    EXPECT_TRUE(muse::contains(changedTypes, ElementType::SHARED_PART));
    EXPECT_TRUE(muse::contains(changedTypes, ElementType::PART));

    // [WHEN] It's undone
    changedTypes.clear();
    score->undoRedo(true, nullptr);

    // [THEN] Only the first flute is in it, and the changes include the shared part and the flute
    EXPECT_TRUE(checkSharedPartExist(sharedPart, { flute1 }));
    EXPECT_FALSE(flute2->sharedPart());
    EXPECT_EQ(sharedPart->nstaves(), 1);
    EXPECT_TRUE(muse::contains(changedTypes, ElementType::SHARED_PART));
    EXPECT_TRUE(muse::contains(changedTypes, ElementType::PART));

    delete score;
}

TEST_F(Engraving_StaveSharingTests, ChangeSharedParts_MoveToOther_RemovesEmptied)
{
    // [GIVEN] Each flute in its own shared part
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + "staveSharing_00.mscx");
    ASSERT_TRUE(score);

    Part* flute1 = score->parts().at(0);
    Part* flute2 = score->parts().at(1);

    SharedPart* sharedPart1 = nullptr;
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Create shared parts"), [&](Transaction& tx) {
        sharedPart1 = EditStaveSharing::createSharedPart(tx, { flute1 });
        EditStaveSharing::createSharedPart(tx, { flute2 });
    });
    ASSERT_TRUE(sharedPart1);
    ASSERT_EQ(score->sharedParts().size(), 2);

    // [WHEN] The second flute moves to the first flute's shared part
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Add to shared part"), [&](Transaction& tx) {
        EditStaveSharing::changeSharedParts(tx, score, SharedPartsChange().join({ flute2 }, sharedPart1));
    });

    // [THEN] Both flutes are in the first shared part, and the second one is removed
    EXPECT_TRUE(checkSharedPartExist(sharedPart1, { flute1, flute2 }));
    ASSERT_EQ(score->sharedParts().size(), 1);
    EXPECT_EQ(score->sharedParts().front(), sharedPart1);

    delete score;
}

TEST_F(Engraving_StaveSharingTests, ChangeSharedParts_Leave)
{
    // [GIVEN] Both flutes in a shared part
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + "staveSharing_00.mscx");
    ASSERT_TRUE(score);

    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Enable stave sharing"), [&](Transaction& tx) {
        EditStaveSharing::toggleStaveSharing(tx, score, true);
    });

    SharedPart* sharedPart = nullptr;
    std::vector<Part*> originParts;
    collectSharedAndOriginParts(score, &sharedPart, originParts);
    ASSERT_TRUE(checkSharedPartExist(sharedPart, originParts));

    Part* flute1 = originParts.at(0);
    Part* flute2 = originParts.at(1);

    ElementTypeSet changedTypes;
    score->changesChannel().onReceive(this, [&changedTypes](const ScoreChanges& changes) {
        changedTypes = changes.changedTypes;
    });

    // [WHEN] The first flute leaves it
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Remove from shared part"), [&](Transaction& tx) {
        EditStaveSharing::changeSharedParts(tx, score, SharedPartsChange().leave({ flute1 }));
    });

    // [THEN] Only the second flute is in it, with one staff, and the changes include the shared part and the flute
    EXPECT_FALSE(flute1->sharedPart());
    EXPECT_TRUE(checkSharedPartExist(sharedPart, { flute2 }));
    EXPECT_EQ(sharedPart->nstaves(), 1);
    EXPECT_TRUE(muse::contains(changedTypes, ElementType::SHARED_PART));
    EXPECT_TRUE(muse::contains(changedTypes, ElementType::PART));

    // [WHEN] It's undone
    changedTypes.clear();
    score->undoRedo(true, nullptr);

    // [THEN] Both flutes are back in the shared part, with two staves, and the changes include the shared part and the flute
    EXPECT_TRUE(checkSharedPartExist(sharedPart, { flute1, flute2 }));
    EXPECT_EQ(sharedPart->nstaves(), 2);
    EXPECT_TRUE(muse::contains(changedTypes, ElementType::SHARED_PART));
    EXPECT_TRUE(muse::contains(changedTypes, ElementType::PART));

    delete score;
}

TEST_F(Engraving_StaveSharingTests, ChangeSharedParts_AllLeave_RemovesSharedPart)
{
    // [GIVEN] Both flutes in a shared part
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + "staveSharing_00.mscx");
    ASSERT_TRUE(score);

    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Enable stave sharing"), [&](Transaction& tx) {
        EditStaveSharing::toggleStaveSharing(tx, score, true);
    });

    SharedPart* sharedPart = nullptr;
    std::vector<Part*> originParts;
    collectSharedAndOriginParts(score, &sharedPart, originParts);
    ASSERT_TRUE(checkSharedPartExist(sharedPart, originParts));

    Part* flute1 = originParts.at(0);
    Part* flute2 = originParts.at(1);

    // [WHEN] Both flutes leave it at once
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Remove from shared part"), [&](Transaction& tx) {
        EditStaveSharing::changeSharedParts(tx, score, SharedPartsChange().leave({ flute1, flute2 }));
    });

    // [THEN] The shared part is removed
    collectSharedAndOriginParts(score, &sharedPart, originParts);
    EXPECT_TRUE(checkSharedPartNotExist(sharedPart, originParts));

    // [WHEN] It's undone
    score->undoRedo(true, nullptr);

    // [THEN] Both flutes are back in the shared part
    collectSharedAndOriginParts(score, &sharedPart, originParts);
    EXPECT_TRUE(checkSharedPartExist(sharedPart, { flute1, flute2 }));

    delete score;
}

TEST_F(Engraving_StaveSharingTests, RemovePart_AboveSharedPart_KeepsCustomVoiceMap)
{
    // [GIVEN] A shared part with the second flute
    // Staves: 0 flute 1 (tracks 0-3), 1 shared part (tracks 4-7), 2 flute 2 (tracks 8-11)
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + "staveSharing_00.mscx");
    ASSERT_TRUE(score);

    Part* flute1 = score->parts().at(0);
    Part* flute2 = score->parts().at(1);

    SharedPart* sharedPart = nullptr;
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Create shared part"), [&](Transaction& tx) {
        sharedPart = EditStaveSharing::createSharedPart(tx, { flute2 });
    });
    ASSERT_TRUE(sharedPart);
    ASSERT_EQ(sharedPart->staff(0)->idx(), 1);
    ASSERT_EQ(flute2->staff(0)->idx(), 2);
    score->doLayout();

    // [GIVEN] From measure 2, the second flute (track 8) is put in voice 2 of the shared staff (track 5)
    Segment* m2Seg = score->crMeasure(1)->first(SegmentType::ChordRest);
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Custom voice map"), [&](Transaction& tx) {
        EditStaveSharing::setTrackMapping(tx, m2Seg, sharedPart, 8, 5);
    });

    auto customVoiceMap = [&]() {
        return sharedPart->exactStaveSharingStateAtTick(m2Seg->tick())->userTrackMap().value();
    };
    ASSERT_EQ(customVoiceMap().at(8), 5);

    // [WHEN] The first flute is removed
    // Staves: 0 shared part (tracks 0-3), 1 flute 2 (tracks 4-7)
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Remove instrument"), [&](Transaction&) {
        score->cmdRemovePart(flute1);
    });
    ASSERT_EQ(sharedPart->staff(0)->idx(), 0);
    ASSERT_EQ(flute2->staff(0)->idx(), 1);

    // [THEN] The second flute (track 4) is still in voice 2 of the shared staff (track 1)
    EXPECT_EQ(customVoiceMap().count(8), 0);
    EXPECT_EQ(customVoiceMap().at(4), 1);

    // [WHEN] It's undone
    score->undoRedo(true, nullptr);

    // [THEN] The second flute (track 8) is back in voice 2 of the shared staff (track 5)
    EXPECT_EQ(customVoiceMap().at(8), 5);

    delete score;
}

TEST_F(Engraving_StaveSharingTests, InsertStaff_AboveSharedPart_KeepsCustomVoiceMap)
{
    // [GIVEN] A shared part with the second flute
    // Staves: 0 flute 1 (tracks 0-3), 1 shared part (tracks 4-7), 2 flute 2 (tracks 8-11)
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + "staveSharing_00.mscx");
    ASSERT_TRUE(score);

    Part* flute1 = score->parts().at(0);
    Part* flute2 = score->parts().at(1);

    SharedPart* sharedPart = nullptr;
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Create shared part"), [&](Transaction& tx) {
        sharedPart = EditStaveSharing::createSharedPart(tx, { flute2 });
    });
    ASSERT_TRUE(sharedPart);
    ASSERT_EQ(sharedPart->staff(0)->idx(), 1);
    ASSERT_EQ(flute2->staff(0)->idx(), 2);
    score->doLayout();

    // [GIVEN] From measure 2, the second flute (track 8) is put in voice 2 of the shared staff (track 5)
    Segment* m2Seg = score->crMeasure(1)->first(SegmentType::ChordRest);
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Custom voice map"), [&](Transaction& tx) {
        EditStaveSharing::setTrackMapping(tx, m2Seg, sharedPart, 8, 5);
    });

    auto customVoiceMap = [&]() {
        return sharedPart->exactStaveSharingStateAtTick(m2Seg->tick())->userTrackMap().value();
    };
    ASSERT_EQ(customVoiceMap().at(8), 5);

    // [WHEN] The first flute gets a second staff
    // Staves: 0-1 flute 1 (tracks 0-7), 2 shared part (tracks 8-11), 3 flute 2 (tracks 12-15)
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Add staff"), [&](Transaction&) {
        Staff* staff = Factory::createStaff(flute1);
        staff->setPart(flute1);
        score->undoInsertStaff(staff, 1, true);
    });
    ASSERT_EQ(sharedPart->staff(0)->idx(), 2);
    ASSERT_EQ(flute2->staff(0)->idx(), 3);

    // [THEN] The second flute (track 12) is still in voice 2 of the shared staff (track 9)
    EXPECT_EQ(customVoiceMap().count(8), 0);
    EXPECT_EQ(customVoiceMap().at(12), 9);

    // [WHEN] It's undone
    score->undoRedo(true, nullptr);

    // [THEN] The second flute (track 8) is back in voice 2 of the shared staff (track 5)
    EXPECT_EQ(customVoiceMap().at(8), 5);

    delete score;
}

TEST_F(Engraving_StaveSharingTests, ChangeSharedParts_Join_MapsNewMemberInCustomVoiceMap)
{
    // [GIVEN] Two flutes playing different notes in measure 2, and a shared part with the first one
    // Staves: 0 shared part (tracks 0-3), 1 flute 1 (tracks 4-7), 2 flute 2 (tracks 8-11)
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + "staveSharing_18.mscx");
    ASSERT_TRUE(score);
    score->style().set(Sid::enableStaveSharing, true);

    Part* flute1 = score->parts().at(0);
    Part* flute2 = score->parts().at(1);

    SharedPart* sharedPart = nullptr;
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Create shared part"), [&](Transaction& tx) {
        sharedPart = EditStaveSharing::createSharedPart(tx, { flute1 });
    });
    ASSERT_TRUE(sharedPart);
    ASSERT_EQ(flute1->staff(0)->idx(), 1);
    score->doLayout();

    // [GIVEN] A custom voice map from measure 2, a copy of the default one: the first flute (track 4) in voice 1 (track 0)
    Measure* m2 = score->crMeasure(1);
    ASSERT_TRUE(m2);
    Segment* m2Seg = m2->first(SegmentType::ChordRest);
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Custom voice map"), [&](Transaction& tx) {
        EditStaveSharing::addStaveSharingChange(tx, m2Seg, sharedPart, false);
    });

    auto customVoiceMap = [&]() {
        return sharedPart->exactStaveSharingStateAtTick(m2->tick())->userTrackMap().value();
    };
    ASSERT_EQ(customVoiceMap(), (SharedTrackMap { { 4, 0 } })) << dump(customVoiceMap());

    // [WHEN] The second flute joins
    // Staves: 0-1 shared part (tracks 0-7), 2 flute 1 (tracks 8-11), 3 flute 2 (tracks 12-15)
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Add to shared part"), [&](Transaction& tx) {
        EditStaveSharing::changeSharedParts(tx, score, SharedPartsChange().join({ flute2 }, sharedPart));
    });
    ASSERT_EQ(flute1->staff(0)->idx(), 2);
    ASSERT_EQ(flute2->staff(0)->idx(), 3);
    score->doLayout();

    // [THEN] The first flute (track 8) stays in voice 1 of the first shared staff (track 0),
    //        and the second flute (track 12) is in voice 1 of its new shared staff (track 4)
    EXPECT_EQ(customVoiceMap(), (SharedTrackMap { { 8, 0 }, { 12, 4 } })) << dump(customVoiceMap());
    ASSERT_TRUE(sharedPart->exactStaveSharingStateAtTick(m2->tick())->isUserMapValid());

    // [THEN] Both flutes are drawn on the shared staves in measure 2
    for (const auto& [originTrack, sharedTrack] : customVoiceMap()) {
        bool hasNotes = false;
        for (Segment* seg = m2->first(SegmentType::ChordRest); seg; seg = seg->next(SegmentType::ChordRest)) {
            const EngravingItem* originItem = seg->element(originTrack);
            if (!originItem) {
                continue;
            }
            hasNotes = hasNotes || originItem->isChord();
            const EngravingItem* sharedItem = seg->element(sharedTrack);
            ASSERT_TRUE(sharedItem && sharedItem->isChordRest())
                << "Origin track " << originTrack << ", tick " << seg->tick().toString().toStdString();
            EXPECT_EQ(sharedItem->type(), originItem->type())
                << "Origin track " << originTrack << ", tick " << seg->tick().toString().toStdString();
            if (originItem->isChord() && sharedItem->isChord()) {
                const Chord* originChord = toChord(originItem);
                const Chord* sharedChord = toChord(sharedItem);
                EXPECT_EQ(sharedChord->notes().size(), originChord->notes().size())
                    << "Origin track " << originTrack << ", tick " << seg->tick().toString().toStdString();
                for (const Note* note : originChord->notes()) {
                    EXPECT_TRUE(sharedChord->findNote(note->pitch()))
                        << "Origin track " << originTrack << ", tick " << seg->tick().toString().toStdString()
                        << ", pitch " << note->pitch();
                }
            }
        }
        EXPECT_TRUE(hasNotes) << "Origin track " << originTrack;
    }

    // [WHEN] It's undone
    score->undoRedo(true, nullptr);

    // [THEN] The custom voice map is as it was
    EXPECT_EQ(customVoiceMap(), (SharedTrackMap { { 4, 0 } })) << dump(customVoiceMap());

    delete score;
}

TEST_F(Engraving_StaveSharingTests, ChangeSharedParts_Join_MapsNewMemberInResetVoiceMap)
{
    // [GIVEN] A shared part with the first flute
    // Staves: 0 shared part (tracks 0-3), 1 flute 1 (tracks 4-7), 2 flute 2 (tracks 8-11)
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + "staveSharing_00.mscx");
    ASSERT_TRUE(score);
    score->style().set(Sid::enableStaveSharing, true);

    Part* flute1 = score->parts().at(0);
    Part* flute2 = score->parts().at(1);

    SharedPart* sharedPart = nullptr;
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Create shared part"), [&](Transaction& tx) {
        sharedPart = EditStaveSharing::createSharedPart(tx, { flute1 });
    });
    ASSERT_TRUE(sharedPart);
    score->doLayout();

    // [GIVEN] A reset from measure 2, storing the first flute (track 4) in voice 1 (track 0)
    Segment* m2Seg = score->crMeasure(1)->first(SegmentType::ChordRest);
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Reset voice map"), [&](Transaction& tx) {
        EditStaveSharing::addStaveSharingChange(tx, m2Seg, sharedPart, true);
    });

    auto m2State = [&]() {
        return sharedPart->exactStaveSharingStateAtTick(m2Seg->tick());
    };
    ASSERT_TRUE(m2State() && m2State()->isReset());
    ASSERT_EQ(m2State()->userTrackMap(), (SharedTrackMap { { 4, 0 } }));

    // [WHEN] The second flute joins
    // Staves: 0-1 shared part (tracks 0-7), 2 flute 1 (tracks 8-11), 3 flute 2 (tracks 12-15)
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Add to shared part"), [&](Transaction& tx) {
        EditStaveSharing::changeSharedParts(tx, score, SharedPartsChange().join({ flute2 }, sharedPart));
    });

    // [THEN] It's still a reset, and the stored map includes the second flute (track 12) on its new shared staff (track 4)
    ASSERT_TRUE(m2State());
    EXPECT_TRUE(m2State()->isReset());
    EXPECT_EQ(m2State()->userTrackMap(), (SharedTrackMap { { 8, 0 }, { 12, 4 } }));

    delete score;
}

TEST_F(Engraving_StaveSharingTests, ChangeSharedParts_Leave_ResetsCustomVoiceMapOnRemovedStaff)
{
    // [GIVEN] Both flutes in a shared part
    // Staves: 0-1 shared part (tracks 0-7), 2 flute 1 (tracks 8-11), 3 flute 2 (tracks 12-15)
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + "staveSharing_00.mscx");
    ASSERT_TRUE(score);
    score->style().set(Sid::enableStaveSharing, true);

    Part* flute1 = score->parts().at(0);
    Part* flute2 = score->parts().at(1);

    SharedPart* sharedPart = nullptr;
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Create shared part"), [&](Transaction& tx) {
        sharedPart = EditStaveSharing::createSharedPart(tx, { flute1, flute2 });
    });
    ASSERT_TRUE(sharedPart);
    ASSERT_EQ(flute1->staff(0)->idx(), 2);
    ASSERT_EQ(flute2->staff(0)->idx(), 3);
    score->doLayout();

    // [GIVEN] From measure 2, the first flute (track 8) is on the second shared staff (track 4),
    //         and the second flute (track 12) on the first one (track 0)
    Segment* m2Seg = score->crMeasure(1)->first(SegmentType::ChordRest);
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Custom voice map"), [&](Transaction& tx) {
        EditStaveSharing::setTrackMapping(tx, m2Seg, sharedPart, 8, 4);
        EditStaveSharing::setTrackMapping(tx, m2Seg, sharedPart, 12, 0);
    });

    auto m2State = [&]() {
        return sharedPart->exactStaveSharingStateAtTick(m2Seg->tick());
    };
    ASSERT_TRUE(m2State());
    ASSERT_EQ(m2State()->userTrackMap(), (SharedTrackMap { { 8, 4 }, { 12, 0 } }));

    // [WHEN] The second flute leaves, so the second shared staff is removed
    // Staves: 0 shared part (tracks 0-3), 1 flute 1 (tracks 4-7), 2 flute 2 (tracks 8-11)
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Remove from shared part"), [&](Transaction& tx) {
        EditStaveSharing::changeSharedParts(tx, score, SharedPartsChange().leave({ flute2 }));
    });
    ASSERT_EQ(sharedPart->nstaves(), 1);
    score->doLayout();

    // [THEN] The custom voice map is reset to the default, and layout keeps it
    ASSERT_TRUE(m2State());
    EXPECT_TRUE(m2State()->isReset());

    // [WHEN] The reset is cleared
    StaveSharingChange* change = toStaveSharingChange(m2Seg->findAnnotation(ElementType::STAVE_SHARING_CHANGE, 0, 0));
    ASSERT_TRUE(change);
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Clear reset"), [&](Transaction& tx) {
        EditStaveSharing::setIsReset(tx, change, false);
    });

    // [THEN] The custom voice map is the default one: the first flute (track 4) on the shared staff (track 0)
    ASSERT_TRUE(m2State());
    EXPECT_FALSE(m2State()->isReset());
    EXPECT_EQ(m2State()->userTrackMap(), (SharedTrackMap { { 4, 0 } }));

    // [WHEN] Clearing the reset is undone
    score->undoRedo(true, nullptr);

    // [THEN] It's a reset again
    ASSERT_TRUE(m2State());
    EXPECT_TRUE(m2State()->isReset());

    // [WHEN] Leaving is undone
    score->undoRedo(true, nullptr);

    // [THEN] The custom voice map is back
    ASSERT_TRUE(m2State());
    EXPECT_FALSE(m2State()->isReset());
    EXPECT_EQ(m2State()->userTrackMap(), (SharedTrackMap { { 8, 4 }, { 12, 0 } }));

    delete score;
}
