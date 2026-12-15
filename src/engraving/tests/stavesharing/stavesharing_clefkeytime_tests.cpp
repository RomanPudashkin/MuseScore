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

TEST_F(Engraving_StaveSharingTests, testHeaderClefsOnSharedStaves)
{
    // [GIVEN] A score with 2 staves, both changing to bass clef at the end of the first measure
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + u"staveSharing_11.mscx");
    ASSERT_TRUE(score);

    // [WHEN] Stave sharing is enabled
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Enable stave sharing"), [&](Transaction& tx) {
        EditStaveSharing::toggleStaveSharing(tx, score, true);
    });
    score->doLayout();

    // [THEN] The final system should have 2 visible staves, both with bass header clefs
    Measure* lastMeasure = score->lastMeasure();
    ASSERT_TRUE(lastMeasure);
    System* lastSystem = lastMeasure->system();
    ASSERT_TRUE(lastSystem);
    Measure* firstMeasure = lastSystem->firstMeasure();
    ASSERT_TRUE(firstMeasure);
    Segment* headerClefSeg = firstMeasure->findSegment(SegmentType::HeaderClef, firstMeasure->tick());
    ASSERT_TRUE(headerClefSeg);

    std::vector<staff_idx_t> visibleStaves;
    for (staff_idx_t staffIdx = 0; staffIdx < lastSystem->staves().size(); ++staffIdx) {
        if (lastSystem->staff(staffIdx)->show()) {
            visibleStaves.push_back(staffIdx);
        }
    }
    ASSERT_EQ(visibleStaves.size(), 2);

    for (staff_idx_t staffIdx : visibleStaves) {
        EngravingItem* item = headerClefSeg->element(staff2track(staffIdx));
        ASSERT_TRUE(item && item->isClef());
        EXPECT_EQ(toClef(item)->clefType(), ClefType::F);
    }

    delete score;
}

TEST_F(Engraving_StaveSharingTests, testHeaderAndCourtesyKeySigsOnSharedStaves)
{
    // [GIVEN] A score with 2 staves, the second changing instrument (and key) at the start of the final system
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + u"staveSharing_12.mscx");
    ASSERT_TRUE(score);

    // [WHEN] Stave sharing is enabled
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Enable stave sharing"), [&](Transaction& tx) {
        EditStaveSharing::toggleStaveSharing(tx, score, true);
    });
    score->doLayout();

    SharedPart* sharedPart = nullptr;
    std::vector<Part*> originParts;
    collectSharedAndOriginParts(score, &sharedPart, originParts);
    ASSERT_TRUE(checkSharedPartExist(sharedPart, originParts));
    ASSERT_EQ(sharedPart->nstaves(), 2);

    const staff_idx_t secondSharedStaff = sharedPart->staff(1)->idx();
    const track_idx_t secondSharedTrack = staff2track(secondSharedStaff);

    Measure* m2 = score->crMeasure(1);
    Measure* m3 = score->crMeasure(2);
    ASSERT_TRUE(m2 && m3);

    // [THEN] The second shared staff should be visible on the final system
    System* lastSystem = score->lastMeasure()->system();
    ASSERT_TRUE(lastSystem);
    ASSERT_EQ(lastSystem->firstMeasure(), m3);
    EXPECT_TRUE(lastSystem->staff(secondSharedStaff)->show());

    // [THEN] It should have a header key signature of A major at the start of bar 3
    Segment* headerKeySigSeg = m3->findSegment(SegmentType::KeySig, m3->tick());
    ASSERT_TRUE(headerKeySigSeg);
    EngravingItem* headerKeySig = headerKeySigSeg->element(secondSharedTrack);
    ASSERT_TRUE(headerKeySig && headerKeySig->isKeySig());
    EXPECT_EQ(toKeySig(headerKeySig)->key(), Key::A);

    // [THEN] There should be a courtesy key signature in the trailer of bar 2
    Segment* courtesyKeySigSeg = m2->findSegment(SegmentType::KeySigAnnounce, m2->endTick());
    ASSERT_TRUE(courtesyKeySigSeg);
    EngravingItem* courtesyKeySig = courtesyKeySigSeg->element(secondSharedTrack);
    ASSERT_TRUE(courtesyKeySig && courtesyKeySig->isKeySig());
    EXPECT_EQ(toKeySig(courtesyKeySig)->key(), Key::A);

    delete score;
}

TEST_F(Engraving_StaveSharingTests, testUserSetFirstClefOnSharedStaves)
{
    // [GIVEN] A score with 2 staves, the second with a user-set header clef at the start of the score
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + u"staveSharing_13.mscx");
    ASSERT_TRUE(score);

    // [WHEN] Stave sharing is enabled
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Enable stave sharing"), [&](Transaction& tx) {
        EditStaveSharing::toggleStaveSharing(tx, score, true);
    });
    score->doLayout();

    SharedPart* sharedPart = nullptr;
    std::vector<Part*> originParts;
    collectSharedAndOriginParts(score, &sharedPart, originParts);
    ASSERT_TRUE(checkSharedPartExist(sharedPart, originParts));
    ASSERT_EQ(originParts.size(), 2);

    Measure* firstMeasure = score->firstMeasure();
    ASSERT_TRUE(firstMeasure);
    Segment* headerClefSeg = firstMeasure->findSegment(SegmentType::HeaderClef, firstMeasure->tick());
    ASSERT_TRUE(headerClefSeg);

    const Staff* secondOriginStaff = originParts.at(1)->staff(0);
    EngravingItem* originClef = headerClefSeg->element(staff2track(secondOriginStaff->idx()));
    ASSERT_TRUE(originClef && originClef->isClef());
    ASSERT_FALSE(originClef->generated());

    // [THEN] The shared staff showing the second origin staff should have the same header clef
    const Staff* sharedStaff = nullptr;
    for (const Staff* staff : sharedPart->staves()) {
        if (sharedPart->originStaffForStaff(staff->idx(), firstMeasure->tick()) == secondOriginStaff) {
            sharedStaff = staff;
            break;
        }
    }
    ASSERT_TRUE(sharedStaff);

    EngravingItem* sharedClef = headerClefSeg->element(staff2track(sharedStaff->idx()));
    ASSERT_TRUE(sharedClef && sharedClef->isClef());
    EXPECT_EQ(toClef(sharedClef)->clefTypeList(), toClef(originClef)->clefTypeList());
    EXPECT_EQ(toClef(sharedClef)->clefTypeList(), ClefTypeList(ClefType::G, ClefType::F));

    delete score;
}

TEST_F(Engraving_StaveSharingTests, testNoCourtesyKeySigWhenMappingChanges)
{
    // [GIVEN] A score with 3 staves, the third in a different key, where the origin mapped to the
    // second shared staff changes from the third staff to the second staff at the start of the second system
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + u"staveSharing_14.mscx");
    ASSERT_TRUE(score);

    // [WHEN] Stave sharing is enabled and the score is laid out again
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Enable stave sharing"), [&](Transaction& tx) {
        EditStaveSharing::toggleStaveSharing(tx, score, true);
    });
    score->setLayoutAll();
    score->doLayout();

    SharedPart* sharedPart = nullptr;
    std::vector<Part*> originParts;
    collectSharedAndOriginParts(score, &sharedPart, originParts);
    ASSERT_TRUE(checkSharedPartExist(sharedPart, originParts));
    ASSERT_EQ(sharedPart->nstaves(), 3);
    ASSERT_EQ(originParts.size(), 3);

    Measure* m2 = score->crMeasure(1);
    Measure* m3 = score->crMeasure(2);
    ASSERT_TRUE(m2 && m3);
    ASSERT_TRUE(m2->system() && m3->system());
    ASSERT_NE(m2->system(), m3->system());

    const staff_idx_t secondSharedStaff = sharedPart->staff(1)->idx();
    ASSERT_EQ(sharedPart->originStaffForStaff(secondSharedStaff, m2->tick()), originParts.at(2)->staff(0));
    ASSERT_EQ(sharedPart->originStaffForStaff(secondSharedStaff, m3->tick()), originParts.at(1)->staff(0));

    // [THEN] There should be no courtesy key signature at the end of the first system
    EXPECT_FALSE(m2->hasCourtesyKeySig());
    Segment* courtesyKeySigSeg = m2->findSegment(SegmentType::KeySigAnnounce, m2->endTick());
    if (courtesyKeySigSeg) {
        EXPECT_FALSE(courtesyKeySigSeg->enabled() && courtesyKeySigSeg->element(staff2track(secondSharedStaff)));
    }

    delete score;
}

TEST_F(Engraving_StaveSharingTests, testTimeSigsFollowOriginWhenMappingChanges)
{
    // [GIVEN] A score with 3 staves, the first two in 3/4 and the third in 6/8, where the origins mapped to the
    // second and third shared staves swap at the start of the second system without any time signature being present
    // 1st system   2nd system
    // 1 -> 1       1 -> 1
    // 2 -> 1       2 -> 2
    // 3 -> 2       3 -> 3
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + u"staveSharing_21.mscx");
    ASSERT_TRUE(score);

    // [WHEN] Stave sharing is enabled and the score is laid out again
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Enable stave sharing"), [&](Transaction& tx) {
        EditStaveSharing::toggleStaveSharing(tx, score, true);
    });
    score->setLayoutAll();
    score->doLayout();

    SharedPart* sharedPart = nullptr;
    std::vector<Part*> originParts;
    collectSharedAndOriginParts(score, &sharedPart, originParts);
    ASSERT_TRUE(checkSharedPartExist(sharedPart, originParts));
    ASSERT_EQ(sharedPart->nstaves(), 3);
    ASSERT_EQ(originParts.size(), 3);

    Measure* m2 = score->crMeasure(1);
    Measure* m3 = score->crMeasure(2);
    ASSERT_TRUE(m2 && m3);
    ASSERT_TRUE(m2->system() && m3->system());
    ASSERT_NE(m2->system(), m3->system());

    const staff_idx_t secondSharedStaff = sharedPart->staff(1)->idx();
    const staff_idx_t thirdSharedStaff = sharedPart->staff(2)->idx();
    ASSERT_EQ(sharedPart->originStaffForStaff(secondSharedStaff, m2->tick()), originParts.at(2)->staff(0));
    ASSERT_EQ(sharedPart->originStaffForStaff(secondSharedStaff, m3->tick()), originParts.at(1)->staff(0));
    ASSERT_EQ(sharedPart->originStaffForStaff(thirdSharedStaff, m3->tick()), originParts.at(2)->staff(0));

    // [THEN] The shared staves should use the time signature of the origin mapped to them in the second system
    for (staff_idx_t sharedStaffIdx : { secondSharedStaff, thirdSharedStaff }) {
        const Staff* originStaff = sharedPart->originStaffForStaff(sharedStaffIdx, m3->tick());
        const TimeSig* sharedTimeSig = score->staff(sharedStaffIdx)->timeSig(m3->tick());
        const TimeSig* originTimeSig = originStaff->timeSig(m3->tick());
        ASSERT_TRUE(sharedTimeSig && originTimeSig);
        // == compares values, which would treat 6/8 and 3/4 as equal
        EXPECT_TRUE(sharedTimeSig->sig().identical(originTimeSig->sig()));
    }

    // [THEN] The 6/8 eighths on the third shared staff should be beamed in groups of 3, like on the origin staff
    const Segment* firstCRSeg = m3->first(SegmentType::ChordRest);
    ASSERT_TRUE(firstCRSeg);
    const ChordRest* sharedCR = toChordRest(firstCRSeg->element(staff2track(thirdSharedStaff)));
    const ChordRest* originCR = toChordRest(firstCRSeg->element(staff2track(originParts.at(2)->staff(0)->idx())));
    ASSERT_TRUE(sharedCR && originCR);
    ASSERT_TRUE(sharedCR->beam() && originCR->beam());
    EXPECT_EQ(originCR->beam()->elements().size(), 3);
    EXPECT_EQ(sharedCR->beam()->elements().size(), originCR->beam()->elements().size());

    delete score;
}

TEST_F(Engraving_StaveSharingTests, testSingleClefChangeAtEndOfSystemOnSharedStave)
{
    // [GIVEN] A score with 2 unison bass clef staves and a line break after bar 2
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + u"staveSharing_22.mscx");
    ASSERT_TRUE(score);

    Measure* m2 = score->crMeasure(1);
    Measure* m3 = score->crMeasure(2);
    ASSERT_TRUE(m2 && m3);

    // [WHEN] Stave sharing is enabled and the first staff changes to treble clef at the start of the second system
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Enable stave sharing"), [&](Transaction& tx) {
        EditStaveSharing::toggleStaveSharing(tx, score, true);
    });

    SharedPart* sharedPart = nullptr;
    std::vector<Part*> originParts;
    collectSharedAndOriginParts(score, &sharedPart, originParts);
    ASSERT_TRUE(checkSharedPartExist(sharedPart, originParts));
    ASSERT_EQ(originParts.size(), 2);

    Staff* firstOriginStaff = originParts.at(0)->staff(0);
    Staff* secondOriginStaff = originParts.at(1)->staff(0);

    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Change clef"), [&](Transaction& tx) {
        EditClef::undoChangeClef(tx, score, firstOriginStaff, m3, ClefType::G);
    });
    score->setLayoutAll();
    score->doLayout();
    ASSERT_NE(m2->system(), m3->system());

    // [THEN] Both origin staves share a stave on the first system, and are split on the second
    const Staff* sharedStaffInFirstSystem = sharedStaffForOrigin(sharedPart, firstOriginStaff, m2->tick());
    ASSERT_TRUE(sharedStaffInFirstSystem);
    EXPECT_EQ(sharedStaffForOrigin(sharedPart, secondOriginStaff, m2->tick()), sharedStaffInFirstSystem);

    const Staff* firstSharedStaff = sharedStaffForOrigin(sharedPart, firstOriginStaff, m3->tick());
    const Staff* secondSharedStaff = sharedStaffForOrigin(sharedPart, secondOriginStaff, m3->tick());
    ASSERT_TRUE(firstSharedStaff && secondSharedStaff);
    ASSERT_NE(firstSharedStaff, secondSharedStaff);

    // [THEN] The shared stave on the first system shows the treble clef change at the end of the system
    Segment* clefSeg = m2->findSegment(SegmentType::Clef, m2->endTick());
    ASSERT_TRUE(clefSeg);
    EngravingItem* courtesyClef = clefSeg->element(staff2track(sharedStaffInFirstSystem->idx()));
    ASSERT_TRUE(courtesyClef && courtesyClef->isClef());
    EXPECT_EQ(toClef(courtesyClef)->clefType(), ClefType::G);

    // [THEN] The split staves on the second system have the header clefs of their origin staves
    Segment* headerClefSeg = m3->findSegment(SegmentType::HeaderClef, m3->tick());
    ASSERT_TRUE(headerClefSeg);
    EngravingItem* firstHeaderClef = headerClefSeg->element(staff2track(firstSharedStaff->idx()));
    EngravingItem* secondHeaderClef = headerClefSeg->element(staff2track(secondSharedStaff->idx()));
    ASSERT_TRUE(firstHeaderClef && firstHeaderClef->isClef());
    ASSERT_TRUE(secondHeaderClef && secondHeaderClef->isClef());
    EXPECT_EQ(toClef(firstHeaderClef)->clefType(), ClefType::G);
    EXPECT_EQ(toClef(secondHeaderClef)->clefType(), ClefType::F);

    delete score;
}

TEST_F(Engraving_StaveSharingTests, testMultipleClefChangesAtEndOfSystemOnSharedStave)
{
    // [GIVEN] A score with 2 unison bass clef staves and a line break after bar 2
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + u"staveSharing_22.mscx");
    ASSERT_TRUE(score);

    Measure* m2 = score->crMeasure(1);
    Measure* m3 = score->crMeasure(2);
    ASSERT_TRUE(m2 && m3);

    // [WHEN] Stave sharing is enabled and both staves change to different clefs at the start of the second system
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Enable stave sharing"), [&](Transaction& tx) {
        EditStaveSharing::toggleStaveSharing(tx, score, true);
    });

    SharedPart* sharedPart = nullptr;
    std::vector<Part*> originParts;
    collectSharedAndOriginParts(score, &sharedPart, originParts);
    ASSERT_TRUE(checkSharedPartExist(sharedPart, originParts));
    ASSERT_EQ(originParts.size(), 2);

    Staff* firstOriginStaff = originParts.at(0)->staff(0);
    Staff* secondOriginStaff = originParts.at(1)->staff(0);

    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Change clefs"), [&](Transaction& tx) {
        EditClef::undoChangeClef(tx, score, firstOriginStaff, m3, ClefType::G);
        EditClef::undoChangeClef(tx, score, secondOriginStaff, m3, ClefType::C3);
    });
    score->setLayoutAll();
    score->doLayout();
    ASSERT_NE(m2->system(), m3->system());

    // [THEN] Both origin staves share a stave on the first system, and are split on the second
    const Staff* sharedStaffInFirstSystem = sharedStaffForOrigin(sharedPart, firstOriginStaff, m2->tick());
    ASSERT_TRUE(sharedStaffInFirstSystem);
    EXPECT_EQ(sharedStaffForOrigin(sharedPart, secondOriginStaff, m2->tick()), sharedStaffInFirstSystem);

    const Staff* firstSharedStaff = sharedStaffForOrigin(sharedPart, firstOriginStaff, m3->tick());
    const Staff* secondSharedStaff = sharedStaffForOrigin(sharedPart, secondOriginStaff, m3->tick());
    ASSERT_TRUE(firstSharedStaff && secondSharedStaff);
    ASSERT_NE(firstSharedStaff, secondSharedStaff);

    // [THEN] The shared stave on the first system shows no clef change at the end of the system
    Segment* clefSeg = m2->findSegment(SegmentType::Clef, m2->endTick());
    ASSERT_TRUE(clefSeg);
    EXPECT_FALSE(clefSeg->element(staff2track(sharedStaffInFirstSystem->idx())));

    // [THEN] The split staves on the second system have the header clefs of their origin staves
    Segment* headerClefSeg = m3->findSegment(SegmentType::HeaderClef, m3->tick());
    ASSERT_TRUE(headerClefSeg);
    EngravingItem* firstHeaderClef = headerClefSeg->element(staff2track(firstSharedStaff->idx()));
    EngravingItem* secondHeaderClef = headerClefSeg->element(staff2track(secondSharedStaff->idx()));
    ASSERT_TRUE(firstHeaderClef && firstHeaderClef->isClef());
    ASSERT_TRUE(secondHeaderClef && secondHeaderClef->isClef());
    EXPECT_EQ(toClef(firstHeaderClef)->clefType(), ClefType::G);
    EXPECT_EQ(toClef(secondHeaderClef)->clefType(), ClefType::C3);

    delete score;
}

TEST_F(Engraving_StaveSharingTests, testMultipleClefChangesMidSystemOnSharedStave)
{
    // [GIVEN] A score with 2 unison bass clef staves and a line break after bar 2
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + u"staveSharing_22.mscx");
    ASSERT_TRUE(score);

    Measure* m1 = score->crMeasure(0);
    Measure* m2 = score->crMeasure(1);
    ASSERT_TRUE(m1 && m2);

    // [WHEN] Stave sharing is enabled and both staves change to tenor clef at the start of bar 2, in the middle of the first system
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Enable stave sharing"), [&](Transaction& tx) {
        EditStaveSharing::toggleStaveSharing(tx, score, true);
    });

    SharedPart* sharedPart = nullptr;
    std::vector<Part*> originParts;
    collectSharedAndOriginParts(score, &sharedPart, originParts);
    ASSERT_TRUE(checkSharedPartExist(sharedPart, originParts));
    ASSERT_EQ(originParts.size(), 2);

    Staff* firstOriginStaff = originParts.at(0)->staff(0);
    Staff* secondOriginStaff = originParts.at(1)->staff(0);

    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Change clefs"), [&](Transaction& tx) {
        EditClef::undoChangeClef(tx, score, firstOriginStaff, m2, ClefType::C4);
        EditClef::undoChangeClef(tx, score, secondOriginStaff, m2, ClefType::C4);
    });
    score->setLayoutAll();
    score->doLayout();
    ASSERT_EQ(m1->system(), m2->system());

    // [THEN] Both origin staves share a stave in bar 1
    const Staff* sharedStaff = sharedStaffForOrigin(sharedPart, firstOriginStaff, m1->tick());
    ASSERT_TRUE(sharedStaff);
    EXPECT_EQ(sharedStaffForOrigin(sharedPart, secondOriginStaff, m1->tick()), sharedStaff);

    // [THEN] The shared stave shows the tenor clef change at the end of bar 1
    Segment* clefSeg = m1->findSegment(SegmentType::Clef, m1->endTick());
    ASSERT_TRUE(clefSeg);
    EngravingItem* sharedClef = clefSeg->element(staff2track(sharedStaff->idx()));
    ASSERT_TRUE(sharedClef && sharedClef->isClef());
    EXPECT_EQ(toClef(sharedClef)->clefType(), ClefType::C4);

    delete score;
}

TEST_F(Engraving_StaveSharingTests, testMatchingClefChangesAtEndOfSystemOnSharedStave)
{
    // [GIVEN] A score with 2 unison bass clef staves and a line break after bar 2
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + u"staveSharing_22.mscx");
    ASSERT_TRUE(score);

    Measure* m2 = score->crMeasure(1);
    Measure* m3 = score->crMeasure(2);
    ASSERT_TRUE(m2 && m3);

    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Enable stave sharing"), [&](Transaction& tx) {
        EditStaveSharing::toggleStaveSharing(tx, score, true);
    });

    SharedPart* sharedPart = nullptr;
    std::vector<Part*> originParts;
    collectSharedAndOriginParts(score, &sharedPart, originParts);
    ASSERT_TRUE(checkSharedPartExist(sharedPart, originParts));
    ASSERT_EQ(originParts.size(), 2);

    Staff* firstOriginStaff = originParts.at(0)->staff(0);
    Staff* secondOriginStaff = originParts.at(1)->staff(0);

    // [WHEN] Both staves change to treble clef at the start of the second system
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Change clefs"), [&](Transaction& tx) {
        EditClef::undoChangeClef(tx, score, firstOriginStaff, m3, ClefType::G);
        EditClef::undoChangeClef(tx, score, secondOriginStaff, m3, ClefType::G);
    });
    score->setLayoutAll();
    score->doLayout();
    ASSERT_NE(m2->system(), m3->system());

    const Staff* sharedStaffInFirstSystem = sharedStaffForOrigin(sharedPart, firstOriginStaff, m2->tick());
    ASSERT_TRUE(sharedStaffInFirstSystem);
    ASSERT_EQ(sharedStaffForOrigin(sharedPart, secondOriginStaff, m2->tick()), sharedStaffInFirstSystem);
    const track_idx_t sharedTrack = staff2track(sharedStaffInFirstSystem->idx());

    // [THEN] The shared stave on the first system shows the treble clef change at the end of the system
    Segment* clefSeg = m2->findSegment(SegmentType::Clef, m2->endTick());
    ASSERT_TRUE(clefSeg);
    EngravingItem* courtesyClef = clefSeg->element(sharedTrack);
    ASSERT_TRUE(courtesyClef && courtesyClef->isClef());
    EXPECT_EQ(toClef(courtesyClef)->clefType(), ClefType::G);

    // [WHEN] The second staff changes to a different clef, so the clefs no longer match
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Change clef"), [&](Transaction& tx) {
        EditClef::undoChangeClef(tx, score, secondOriginStaff, m3, ClefType::C3);
    });
    score->setLayoutAll();
    score->doLayout();
    ASSERT_NE(m2->system(), m3->system());
    ASSERT_EQ(sharedStaffForOrigin(sharedPart, firstOriginStaff, m2->tick()), sharedStaffInFirstSystem);
    ASSERT_EQ(sharedStaffForOrigin(sharedPart, secondOriginStaff, m2->tick()), sharedStaffInFirstSystem);

    // [THEN] The previous shared clef at the end of the system is removed
    clefSeg = m2->findSegment(SegmentType::Clef, m2->endTick());
    ASSERT_TRUE(clefSeg);
    EXPECT_FALSE(clefSeg->element(sharedTrack));

    delete score;
}

TEST_F(Engraving_StaveSharingTests, testEndOfSystemClefChangeOnOneOfSeveralSharedStaves)
{
    // [GIVEN] A score with 3 treble clef staves and a line break after bar 2, where on the first system
    // the first two staves share the first shared stave and the third staff is on the second shared stave
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + u"staveSharing_21.mscx");
    ASSERT_TRUE(score);

    Measure* m2 = score->crMeasure(1);
    Measure* m3 = score->crMeasure(2);
    ASSERT_TRUE(m2 && m3);

    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Enable stave sharing"), [&](Transaction& tx) {
        EditStaveSharing::toggleStaveSharing(tx, score, true);
    });

    SharedPart* sharedPart = nullptr;
    std::vector<Part*> originParts;
    collectSharedAndOriginParts(score, &sharedPart, originParts);
    ASSERT_TRUE(checkSharedPartExist(sharedPart, originParts));
    ASSERT_EQ(originParts.size(), 3);

    Staff* firstOriginStaff = originParts.at(0)->staff(0);
    Staff* secondOriginStaff = originParts.at(1)->staff(0);
    Staff* thirdOriginStaff = originParts.at(2)->staff(0);

    // [WHEN] Only the third staff changes clef at the start of the second system
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Change clef"), [&](Transaction& tx) {
        EditClef::undoChangeClef(tx, score, thirdOriginStaff, m3, ClefType::F);
    });
    score->setLayoutAll();
    score->doLayout();
    ASSERT_NE(m2->system(), m3->system());

    const Staff* firstSharedStaff = sharedStaffForOrigin(sharedPart, firstOriginStaff, m2->tick());
    const Staff* thirdSharedStaff = sharedStaffForOrigin(sharedPart, thirdOriginStaff, m2->tick());
    ASSERT_TRUE(firstSharedStaff && thirdSharedStaff);
    ASSERT_EQ(sharedStaffForOrigin(sharedPart, secondOriginStaff, m2->tick()), firstSharedStaff);
    ASSERT_NE(firstSharedStaff, thirdSharedStaff);

    // [THEN] Only the shared stave showing the third staff has the clef change at the end of the system
    Segment* clefSeg = m2->findSegment(SegmentType::Clef, m2->endTick());
    ASSERT_TRUE(clefSeg);
    EXPECT_FALSE(clefSeg->element(staff2track(firstSharedStaff->idx())));
    EngravingItem* courtesyClef = clefSeg->element(staff2track(thirdSharedStaff->idx()));
    ASSERT_TRUE(courtesyClef && courtesyClef->isClef());
    EXPECT_EQ(toClef(courtesyClef)->clefType(), ClefType::F);

    delete score;
}

TEST_F(Engraving_StaveSharingTests, testPreferFlatsOnSharedStaves)
{
    // [GIVEN] Flute and two clarinets preferring flats, with a key change to E major (concert) for all staves in m.2
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + u"staveSharing_09.mscx");
    ASSERT_TRUE(score);

    const Fraction keyChangeTick = score->crMeasure(1)->tick();

    // [WHEN] Stave sharing is enabled
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Enable stave sharing"), [&](Transaction& tx) {
        EditStaveSharing::toggleStaveSharing(tx, score, true);
    });
    score->doLayout();

    SharedPart* sharedPart = nullptr;
    std::vector<Part*> originParts;
    collectSharedAndOriginParts(score, &sharedPart, originParts);
    ASSERT_TRUE(checkSharedPartExist(sharedPart, originParts));
    ASSERT_EQ(sharedPart->nstaves(), 2);

    // [THEN] The shared staves show G♭ major, like the origin staves
    for (const Part* originPart : sharedPart->originParts()) {
        EXPECT_EQ(originPart->staff(0)->key(keyChangeTick), Key::G_B);
    }
    for (const Staff* sharedStaff : sharedPart->staves()) {
        if (sharedPart->originPartForStaff(sharedStaff->idx(), keyChangeTick)) {
            EXPECT_EQ(sharedStaff->key(keyChangeTick), Key::G_B);
        }
    }
    checkSharedKeysMatchOrigins(sharedPart, keyChangeTick);

    // [WHEN] Concert pitch is toggled on and off
    toggleConcertPitch(score);
    score->doLayout();

    // [THEN] The shared staves still match the origin staves
    checkSharedKeysMatchOrigins(sharedPart, keyChangeTick);

    delete score;
}

TEST_F(Engraving_StaveSharingTests, testInstrumentChangeForAllOriginParts)
{
    // [GIVEN] Flute and two clarinets, both changing to alto saxophone in m.2, with a key change to G major (concert) for all staves in m.4
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + u"staveSharing_10.mscx");
    ASSERT_TRUE(score);

    const Fraction instrumentChangeTick = score->crMeasure(1)->tick();
    const Fraction keyChangeTick = score->crMeasure(3)->tick();

    // [WHEN] Stave sharing is enabled
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Enable stave sharing"), [&](Transaction& tx) {
        EditStaveSharing::toggleStaveSharing(tx, score, true);
    });
    score->doLayout();

    SharedPart* sharedPart = nullptr;
    std::vector<Part*> originParts;
    collectSharedAndOriginParts(score, &sharedPart, originParts);
    ASSERT_TRUE(checkSharedPartExist(sharedPart, originParts));
    ASSERT_EQ(sharedPart->nstaves(), 2);

    // [THEN] The shared staves show E major from m.4, like the origin staves
    for (const Part* originPart : sharedPart->originParts()) {
        EXPECT_EQ(originPart->staff(0)->key(keyChangeTick), Key::E);
    }
    for (const Staff* sharedStaff : sharedPart->staves()) {
        if (sharedPart->originPartForStaff(sharedStaff->idx(), keyChangeTick)) {
            EXPECT_EQ(sharedStaff->key(keyChangeTick), Key::E);
        }
    }
    checkSharedKeysMatchOrigins(sharedPart, instrumentChangeTick);
    checkSharedKeysMatchOrigins(sharedPart, keyChangeTick);

    delete score;
}

TEST_F(Engraving_StaveSharingTests, testNoStaleHeaderKeySigAfterDisablingStaveSharing)
{
    // [GIVEN] Two clarinets with a key change in m.2, and m.8 at the start of the second system
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + u"staleHeaderKeySig.mscx");
    ASSERT_TRUE(score);

    // [WHEN] Stave sharing is enabled, then disabled
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Enable stave sharing"), [&](Transaction& tx) {
        EditStaveSharing::toggleStaveSharing(tx, score, true);
    });
    score->doLayout();

    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Disable stave sharing"), [&](Transaction& tx) {
        EditStaveSharing::toggleStaveSharing(tx, score, false);
    });
    score->doLayout();

    // [WHEN] A system break is added at measure 3
    Measure* m3 = score->crMeasure(2);
    Measure* m8 = score->crMeasure(7);
    ASSERT_TRUE(m3 && m8);
    ASSERT_TRUE(m8->system());
    ASSERT_EQ(m8->system()->firstMeasure(), m8);

    score->startCmd(muse::TranslatableString::untranslatable("Add system break"));
    m3->undoSetLineBreak(true);
    score->endCmd();
    score->doLayout();

    // [THEN] Measure 8 should not be the start of a system
    ASSERT_TRUE(m8->system());
    ASSERT_NE(m8->system()->firstMeasure(), m8);

    // [THEN] Measure 8 should not have a key signature on any staff
    const Segment* keySigSeg = m8->findSegment(SegmentType::KeySig, m8->tick());
    if (keySigSeg && keySigSeg->enabled()) {
        for (staff_idx_t staffIdx = 0; staffIdx < score->nstaves(); ++staffIdx) {
            EXPECT_FALSE(keySigSeg->element(staff2track(staffIdx))) << "Key signature in measure 8 on staff " << staffIdx;
        }
    }

    delete score;
}

TEST_F(Engraving_StaveSharingTests, testHeaderKeySigUpdatedWhenStavesSplitMidSystem)
{
    // [GIVEN] Two clarinets in D major, resting until crossing voices in m.3, with a line break after m.4
    // The first system must not be the last on the page, as page layout rebuilds the last system's header
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + u"staleHeaderKeySigAfterMappingChange.mscx");
    ASSERT_TRUE(score);

    // [WHEN] Stave sharing is enabled
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Enable stave sharing"), [&](Transaction& tx) {
        EditStaveSharing::toggleStaveSharing(tx, score, true);
    });
    score->doLayout();

    SharedPart* sharedPart = nullptr;
    std::vector<Part*> originParts;
    collectSharedAndOriginParts(score, &sharedPart, originParts);
    ASSERT_TRUE(checkSharedPartExist(sharedPart, originParts));
    ASSERT_EQ(sharedPart->nstaves(), 2);

    Measure* m1 = score->crMeasure(0);
    Measure* m3 = score->crMeasure(2);
    ASSERT_TRUE(m1 && m3);
    ASSERT_TRUE(m1->system());
    ASSERT_EQ(m1->system(), m3->system());
    ASSERT_NE(m1->system(), score->lastMeasure()->system());

    // [THEN] The second shared staff should show the second clarinet from the start of the system
    const staff_idx_t secondSharedStaff = sharedPart->staff(1)->idx();
    ASSERT_EQ(sharedPart->originStaffForStaff(secondSharedStaff, m1->tick()), originParts.at(1)->staff(0));
    EXPECT_TRUE(m1->system()->staff(secondSharedStaff)->show());

    // [THEN] Its header key signature should be D major, not the C major from before the staves split
    Segment* headerKeySigSeg = m1->findSegment(SegmentType::KeySig, m1->tick());
    ASSERT_TRUE(headerKeySigSeg);
    EngravingItem* headerKeySig = headerKeySigSeg->element(staff2track(secondSharedStaff));
    ASSERT_TRUE(headerKeySig && headerKeySig->isKeySig());
    EXPECT_EQ(toKeySig(headerKeySig)->key(), Key::D);

    delete score;
}

TEST_F(Engraving_StaveSharingTests, testNoStaleSystemHeaderAfterTogglingStaveSharingAndAddingSystemBreaks)
{
    // [GIVEN] A new score with two clarinets
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + u"staleHeaderAfterSystemBreaks.mscx");
    ASSERT_TRUE(score);

    auto toggleStaveSharing = [score](bool enable) {
        score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Toggle stave sharing"), [&](Transaction& tx) {
            EditStaveSharing::toggleStaveSharing(tx, score, enable);
        });
    };

    auto addSystemBreak = [score](int measureIdx) {
        Measure* m = score->crMeasure(measureIdx);
        ASSERT_TRUE(m);
        score->startCmd(muse::TranslatableString::untranslatable("Add system break"));
        m->undoSetLineBreak(true);
        score->endCmd();
    };

    // [WHEN] Stave sharing is toggled on and off, then a system break is added at the end of m.2,
    // then stave sharing is toggled on and off, then a system break is added at the end of m.4,
    // then stave sharing is toggled on
    toggleStaveSharing(true);
    toggleStaveSharing(false);
    addSystemBreak(1);
    toggleStaveSharing(true);
    toggleStaveSharing(false);
    addSystemBreak(3);
    toggleStaveSharing(true);

    // [THEN] Only measures starting a system should have a header clef, header key signature or start barline
    for (Measure* m = score->firstMeasure(); m; m = m->nextMeasure()) {
        ASSERT_TRUE(m->system());
        if (m->isFirstInSystem()) {
            continue;
        }

        for (const Segment& seg : m->segments()) {
            const bool isHeaderSeg = seg.isHeaderClefType() || (seg.isKeySigType() && seg.header()) || seg.isBeginBarLineType();
            if (!isHeaderSeg || !seg.enabled()) {
                continue;
            }
            for (staff_idx_t staffIdx = 0; staffIdx < score->nstaves(); ++staffIdx) {
                EXPECT_FALSE(seg.element(staff2track(staffIdx)))
                    << seg.subTypeName() << " in measure " << m->measureNumber() + 1 << " on staff " << staffIdx;
            }
        }
    }

    delete score;
}
