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

TEST_F(Engraving_StaveSharingTests, testChordsDontCombine)
{
    // [GIVEN] 3 flutes, with one measure per system:
    // m1: flute 1 plays a chord, flutes 2 and 3 play single notes
    // m2: flutes 1 and 2 play the same chord
    // m3: flutes 1 and 2 play different chords with the same number of notes, flute 3 has a bar rest
    // m5: all three flutes play the same chord with the same grace note
    // (m4, with flute 1 in two voices, isn't checked here)
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + u"staveSharing_23.mscx");
    ASSERT_TRUE(score);
    ASSERT_FALSE(score->style().styleB(Sid::allowVoiceCrossing));

    // [WHEN] Stave sharing is enabled
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Enable stave sharing"), [&](Transaction& tx) {
        EditStaveSharing::toggleStaveSharing(tx, score, true);
    });
    score->doLayout();

    SharedPart* sharedPart = nullptr;
    std::vector<Part*> originParts;
    collectSharedAndOriginParts(score, &sharedPart, originParts);
    ASSERT_TRUE(checkSharedPartExist(sharedPart, originParts));
    ASSERT_EQ(originParts.size(), 3);

    const track_idx_t origin1 = staff2track(originParts.at(0)->staff(0)->idx());
    const track_idx_t origin2 = staff2track(originParts.at(1)->staff(0)->idx());
    const track_idx_t origin3 = staff2track(originParts.at(2)->staff(0)->idx());
    const track_idx_t shared1 = staff2track(sharedPart->staff(0)->idx());
    const track_idx_t shared1Voice2 = staff2track(sharedPart->staff(0)->idx(), 1);
    const track_idx_t shared2 = staff2track(sharedPart->staff(1)->idx());
    const track_idx_t shared2Voice2 = staff2track(sharedPart->staff(1)->idx(), 1);
    const track_idx_t shared3 = staff2track(sharedPart->staff(2)->idx());

    // [THEN] Instruments with chords have a voice to themselves
    const std::map<int, SharedTrackMap> expectedTrackMaps = {
        { 0, { { origin1, shared1 }, { origin2, shared1Voice2 }, { origin3, shared1Voice2 } } }, // m1: chord in its own voice
        { 1, { { origin1, shared1 }, { origin2, shared2 }, { origin3, shared2Voice2 } } },       // m2: identical chords don't combine
        { 2, { { origin1, shared1 }, { origin2, shared1Voice2 }, { origin3, shared2 } } },       // m3: different chords don't combine
        { 4, { { origin1, shared1 }, { origin2, shared2 }, { origin3, shared3 } } },             // m5: nor with grace notes
    };

    for (const auto& [measureIdx, expectedTrackMap] : expectedTrackMaps) {
        Measure* m = score->crMeasure(measureIdx);
        ASSERT_TRUE(m);
        const SharedTrackMap& trackMap = sharedPart->staveSharingStateAtTick(m->tick()).sharedTrackMap();
        EXPECT_EQ(trackMap, expectedTrackMap) << "Measure " << measureIdx + 1 << ": " << dump(trackMap);
    }

    // [THEN] Every note of a chord is copied to the shared stave
    const Measure* m1 = score->crMeasure(0);
    const Measure* m2 = score->crMeasure(1);
    const Measure* m3 = score->crMeasure(2);
    const Measure* m5 = score->crMeasure(4);
    EXPECT_EQ(chordPitchesInMeasure(m1, shared1), (std::vector<int> { 72, 76 }));
    EXPECT_EQ(chordPitchesInMeasure(m1, shared1Voice2), (std::vector<int> { 65, 67 }));
    EXPECT_EQ(chordPitchesInMeasure(m2, shared1), (std::vector<int> { 72, 76 }));
    EXPECT_EQ(chordPitchesInMeasure(m2, shared2), (std::vector<int> { 72, 76 }));
    EXPECT_EQ(chordPitchesInMeasure(m3, shared1), (std::vector<int> { 72, 76 }));
    EXPECT_EQ(chordPitchesInMeasure(m3, shared1Voice2), (std::vector<int> { 67, 71 }));

    // [THEN] Each flute's grace note is copied to its own shared chord, with no unison
    for (track_idx_t sharedTrack : { shared1, shared2, shared3 }) {
        const Chord* sharedChord = chordInMeasure(m5, sharedTrack);
        ASSERT_TRUE(sharedChord);
        ASSERT_EQ(sharedChord->graceNotes().size(), 1);
        const std::vector<Note*>& graceNotes = sharedChord->graceNotes().front()->notes();
        ASSERT_EQ(graceNotes.size(), 1);
        EXPECT_EQ(graceNotes.front()->pitch(), 74);
        EXPECT_EQ(graceNotes.front()->originItems().size(), 1);
    }

    // [THEN] The score should not be corrupt
    EXPECT_TRUE(score->sanityCheck());
    delete score;
}

TEST_F(Engraving_StaveSharingTests, testUserTrackMapCombinesUnisonChords)
{
    // [GIVEN] 3 flutes, with flutes 1 and 2 playing the same chord in measure 2, and stave sharing enabled
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + u"staveSharing_23.mscx");
    ASSERT_TRUE(score);
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Enable stave sharing"), [&](Transaction& tx) {
        EditStaveSharing::toggleStaveSharing(tx, score, true);
    });
    score->doLayout();

    SharedPart* sharedPart = nullptr;
    std::vector<Part*> originParts;
    collectSharedAndOriginParts(score, &sharedPart, originParts);
    ASSERT_TRUE(checkSharedPartExist(sharedPart, originParts));
    ASSERT_EQ(originParts.size(), 3);

    const track_idx_t origin1 = staff2track(originParts.at(0)->staff(0)->idx());
    const track_idx_t origin2 = staff2track(originParts.at(1)->staff(0)->idx());
    const track_idx_t origin3 = staff2track(originParts.at(2)->staff(0)->idx());
    const track_idx_t shared1 = staff2track(sharedPart->staff(0)->idx());
    const track_idx_t shared2 = staff2track(sharedPart->staff(1)->idx());

    // [WHEN] A user track map puts flutes 1 and 2 in the same voice in measure 2
    Measure* m2 = score->crMeasure(1);
    ASSERT_TRUE(m2);
    const SharedTrackMap userTrackMap = { { origin1, shared1 }, { origin2, shared1 }, { origin3, shared2 } };
    setUserTrackMap(score, sharedPart, m2, userTrackMap);

    // [THEN] The user track map is valid and used
    std::optional<StaveSharingState> state = sharedPart->exactStaveSharingStateAtTick(m2->tick());
    ASSERT_TRUE(state && state->userTrackMap());
    EXPECT_TRUE(state->isUserMapValid());
    EXPECT_EQ(state->sharedTrackMap(), userTrackMap) << dump(state->sharedTrackMap());

    // [THEN] The chords are combined note by note
    const Chord* sharedChord = chordInMeasure(m2, shared1);
    ASSERT_TRUE(sharedChord);
    ASSERT_EQ(sharedChord->notes().size(), 2);
    for (const Note* note : sharedChord->notes()) {
        EXPECT_EQ(note->originItems().size(), 2);
    }

    // [THEN] The chord has a single unison label for the 2 flutes
    const String expectedLabel = score->style().styleSt(Sid::textForUnisonLabel) + u"2";
    EXPECT_EQ(staveSharingLabelTexts(m2, shared1), (std::vector<String> { expectedLabel }));

    // [THEN] The score should not be corrupt
    EXPECT_TRUE(score->sanityCheck());
    delete score;
}

TEST_F(Engraving_StaveSharingTests, testUserTrackMapRejectsDifferentChords)
{
    // [GIVEN] 3 flutes, with flutes 1 and 2 playing different chords with the same number of notes in measure 3
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + u"staveSharing_23.mscx");
    ASSERT_TRUE(score);
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Enable stave sharing"), [&](Transaction& tx) {
        EditStaveSharing::toggleStaveSharing(tx, score, true);
    });
    score->doLayout();

    SharedPart* sharedPart = nullptr;
    std::vector<Part*> originParts;
    collectSharedAndOriginParts(score, &sharedPart, originParts);
    ASSERT_TRUE(checkSharedPartExist(sharedPart, originParts));
    ASSERT_EQ(originParts.size(), 3);

    const track_idx_t origin1 = staff2track(originParts.at(0)->staff(0)->idx());
    const track_idx_t origin2 = staff2track(originParts.at(1)->staff(0)->idx());
    const track_idx_t origin3 = staff2track(originParts.at(2)->staff(0)->idx());
    const track_idx_t shared1 = staff2track(sharedPart->staff(0)->idx());
    const track_idx_t shared1Voice2 = staff2track(sharedPart->staff(0)->idx(), 1);
    const track_idx_t shared2 = staff2track(sharedPart->staff(1)->idx());

    // [WHEN] A user track map puts flutes 1 and 2 in the same voice in measure 3
    Measure* m3 = score->crMeasure(2);
    ASSERT_TRUE(m3);
    setUserTrackMap(score, sharedPart, m3, { { origin1, shared1 }, { origin2, shared1 }, { origin3, shared2 } });

    // [THEN] The user track map is invalid, and the computed map is used
    std::optional<StaveSharingState> state = sharedPart->exactStaveSharingStateAtTick(m3->tick());
    ASSERT_TRUE(state && state->userTrackMap());
    EXPECT_FALSE(state->isUserMapValid());
    const SharedTrackMap computedTrackMap = { { origin1, shared1 }, { origin2, shared1Voice2 }, { origin3, shared2 } };
    EXPECT_EQ(state->sharedTrackMap(), computedTrackMap) << dump(state->sharedTrackMap());

    // [THEN] The score should not be corrupt
    EXPECT_TRUE(score->sanityCheck());
    delete score;
}

TEST_F(Engraving_StaveSharingTests, testUserTrackMapCombinesUnisonChordsWithGraceNotes)
{
    // [GIVEN] 3 flutes, all playing the same chord with the same grace note in measure 5
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + u"staveSharing_23.mscx");
    ASSERT_TRUE(score);
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Enable stave sharing"), [&](Transaction& tx) {
        EditStaveSharing::toggleStaveSharing(tx, score, true);
    });
    score->doLayout();

    SharedPart* sharedPart = nullptr;
    std::vector<Part*> originParts;
    collectSharedAndOriginParts(score, &sharedPart, originParts);
    ASSERT_TRUE(checkSharedPartExist(sharedPart, originParts));
    ASSERT_EQ(originParts.size(), 3);

    const track_idx_t origin1 = staff2track(originParts.at(0)->staff(0)->idx());
    const track_idx_t origin2 = staff2track(originParts.at(1)->staff(0)->idx());
    const track_idx_t origin3 = staff2track(originParts.at(2)->staff(0)->idx());
    const track_idx_t shared1 = staff2track(sharedPart->staff(0)->idx());

    // [WHEN] A user track map puts all three flutes in the same voice in measure 5
    Measure* m5 = score->crMeasure(4);
    ASSERT_TRUE(m5);
    const SharedTrackMap userTrackMap = { { origin1, shared1 }, { origin2, shared1 }, { origin3, shared1 } };
    setUserTrackMap(score, sharedPart, m5, userTrackMap);

    // [THEN] The user track map is valid and used
    std::optional<StaveSharingState> state = sharedPart->exactStaveSharingStateAtTick(m5->tick());
    ASSERT_TRUE(state && state->userTrackMap());
    EXPECT_TRUE(state->isUserMapValid());
    EXPECT_EQ(state->sharedTrackMap(), userTrackMap) << dump(state->sharedTrackMap());

    // [THEN] The chords and their grace notes are combined note by note
    const Chord* sharedChord = chordInMeasure(m5, shared1);
    ASSERT_TRUE(sharedChord);
    ASSERT_EQ(sharedChord->notes().size(), 2);
    for (const Note* note : sharedChord->notes()) {
        EXPECT_EQ(note->originItems().size(), 3);
    }
    ASSERT_EQ(sharedChord->graceNotes().size(), 1);
    const std::vector<Note*>& graceNotes = sharedChord->graceNotes().front()->notes();
    ASSERT_EQ(graceNotes.size(), 1);
    EXPECT_EQ(graceNotes.front()->originItems().size(), 3);

    // [THEN] The score should not be corrupt
    EXPECT_TRUE(score->sanityCheck());
    delete score;
}

TEST_F(Engraving_StaveSharingTests, testTiedChordOnSharedStave)
{
    // [GIVEN] 3 flutes, with flute 1 playing a chord in measure 6 tied to the same chord in measure 7
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + u"staveSharing_23.mscx");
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
    const track_idx_t origin1 = staff2track(originParts.at(0)->staff(0)->idx());
    const track_idx_t shared1 = staff2track(sharedPart->staff(0)->idx());

    const Chord* originM7Chord = chordInMeasure(score->crMeasure(6), origin1);
    ASSERT_TRUE(originM7Chord);
    for (const Note* note : originM7Chord->notes()) {
        ASSERT_TRUE(note->tieBack()) << "origin pitch " << note->pitch();
    }

    // [THEN] Every note of the shared chord in measure 7 is tied from the note of the same pitch in measure 6
    const Chord* m6Chord = chordInMeasure(score->crMeasure(5), shared1);
    const Chord* m7Chord = chordInMeasure(score->crMeasure(6), shared1);
    ASSERT_TRUE(m6Chord && m7Chord);
    ASSERT_EQ(m6Chord->notes().size(), 2);
    ASSERT_EQ(m7Chord->notes().size(), 2);
    for (const Note* note : m7Chord->notes()) {
        const Tie* tieBack = note->tieBack();
        ASSERT_TRUE(tieBack) << "pitch " << note->pitch();
        const Note* startNote = tieBack->startNote();
        ASSERT_TRUE(startNote) << "pitch " << note->pitch();
        EXPECT_EQ(startNote->chord(), m6Chord);
        EXPECT_EQ(startNote->pitch(), note->pitch());
        EXPECT_EQ(tieBack->originItems().size(), 1);
    }

    // [THEN] The score should not be corrupt
    EXPECT_TRUE(score->sanityCheck());
    delete score;
}

TEST_F(Engraving_StaveSharingTests, testMultipleVoicesTakeWholeStave)
{
    // [GIVEN] 3 flutes, with flute 1 having notes in voices 1 and 2 in measure 4
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + u"staveSharing_23.mscx");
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
    ASSERT_EQ(originParts.size(), 3);

    const staff_idx_t originStaff1 = originParts.at(0)->staff(0)->idx();
    const track_idx_t origin1 = staff2track(originStaff1);
    const track_idx_t origin2 = staff2track(originParts.at(1)->staff(0)->idx());
    const track_idx_t origin3 = staff2track(originParts.at(2)->staff(0)->idx());
    const staff_idx_t sharedStaff1 = sharedPart->staff(0)->idx();
    const track_idx_t shared1 = staff2track(sharedStaff1);
    const track_idx_t shared2 = staff2track(sharedPart->staff(1)->idx());

    // [THEN] Flute 1 takes the whole first shared stave, with each of its voices in the same shared voice
    Measure* m4 = score->crMeasure(3);
    ASSERT_TRUE(m4);
    const SharedTrackMap expectedTrackMap = {
        { origin1, shared1 },
        { staff2track(originStaff1, 1), staff2track(sharedStaff1, 1) },
        { staff2track(originStaff1, 2), staff2track(sharedStaff1, 2) },
        { staff2track(originStaff1, 3), staff2track(sharedStaff1, 3) },
        { origin2, shared2 },
        { origin3, shared2 },
    };
    const SharedTrackMap& trackMap = sharedPart->staveSharingStateAtTick(m4->tick()).sharedTrackMap();
    EXPECT_EQ(trackMap, expectedTrackMap) << dump(trackMap);

    // [THEN] Voice 2 of flute 1 is copied to the shared stave
    EXPECT_EQ(chordPitchesInMeasure(m4, shared1), (std::vector<int> { 72 }));
    EXPECT_EQ(chordPitchesInMeasure(m4, staff2track(sharedStaff1, 1)), (std::vector<int> { 60 }));
    EXPECT_EQ(chordPitchesInMeasure(m4, shared2), (std::vector<int> { 65, 69 }));

    // [THEN] The score should not be corrupt
    EXPECT_TRUE(score->sanityCheck());
    delete score;
}

TEST_F(Engraving_StaveSharingTests, testMultipleVoicesAfterSingleVoice)
{
    // [GIVEN] 3 flutes, with flute 2 having notes in voices 1 and 2 in measure 8, and flutes 1 and 3 in one voice
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + u"staveSharing_23.mscx");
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
    ASSERT_EQ(originParts.size(), 3);

    const track_idx_t origin1 = staff2track(originParts.at(0)->staff(0)->idx());
    const staff_idx_t originStaff2 = originParts.at(1)->staff(0)->idx();
    const track_idx_t origin3 = staff2track(originParts.at(2)->staff(0)->idx());
    const staff_idx_t sharedStaff2 = sharedPart->staff(1)->idx();
    const track_idx_t shared1 = staff2track(sharedPart->staff(0)->idx());
    const track_idx_t shared3 = staff2track(sharedPart->staff(2)->idx());

    // [THEN] Flute 2 moves on from the stave flute 1 is on to a stave of its own, and flute 3 moves on to the next stave
    Measure* m8 = score->crMeasure(7);
    ASSERT_TRUE(m8);
    const SharedTrackMap expectedTrackMap = {
        { origin1, shared1 },
        { staff2track(originStaff2, 0), staff2track(sharedStaff2, 0) },
        { staff2track(originStaff2, 1), staff2track(sharedStaff2, 1) },
        { staff2track(originStaff2, 2), staff2track(sharedStaff2, 2) },
        { staff2track(originStaff2, 3), staff2track(sharedStaff2, 3) },
        { origin3, shared3 },
    };
    const SharedTrackMap& trackMap = sharedPart->staveSharingStateAtTick(m8->tick()).sharedTrackMap();
    EXPECT_EQ(trackMap, expectedTrackMap) << dump(trackMap);

    // [THEN] Both voices of flute 2 are copied to its shared stave
    EXPECT_EQ(chordPitchesInMeasure(m8, staff2track(sharedStaff2, 0)), (std::vector<int> { 69 }));
    EXPECT_EQ(chordPitchesInMeasure(m8, staff2track(sharedStaff2, 1)), (std::vector<int> { 60 }));

    // [THEN] The score should not be corrupt
    EXPECT_TRUE(score->sanityCheck());
    delete score;
}

TEST_F(Engraving_StaveSharingTests, testBarRestInVoice2IsNotMultipleVoices)
{
    // [GIVEN] 3 flutes playing compatible single notes in measure 9, with only a bar rest in voice 2 of flute 1
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + u"staveSharing_23.mscx");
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
    ASSERT_EQ(originParts.size(), 3);

    const track_idx_t origin1 = staff2track(originParts.at(0)->staff(0)->idx());
    const track_idx_t origin2 = staff2track(originParts.at(1)->staff(0)->idx());
    const track_idx_t origin3 = staff2track(originParts.at(2)->staff(0)->idx());
    const track_idx_t shared1 = staff2track(sharedPart->staff(0)->idx());

    // [THEN] The bar rest doesn't count as a second voice, so all three flutes combine into one voice
    Measure* m9 = score->crMeasure(8);
    ASSERT_TRUE(m9);
    const SharedTrackMap expectedTrackMap = { { origin1, shared1 }, { origin2, shared1 }, { origin3, shared1 } };
    const SharedTrackMap& trackMap = sharedPart->staveSharingStateAtTick(m9->tick()).sharedTrackMap();
    EXPECT_EQ(trackMap, expectedTrackMap) << dump(trackMap);
    EXPECT_EQ(chordPitchesInMeasure(m9, shared1), (std::vector<int> { 65, 69, 72 }));

    // [THEN] The score should not be corrupt
    EXPECT_TRUE(score->sanityCheck());
    delete score;
}

TEST_F(Engraving_StaveSharingTests, testItemsOnStaveOfPartWithMultipleVoicesKeepOriginSettings)
{
    // [GIVEN] 3 flutes, with flute 1 having notes in voices 1 and 2 and a dynamic in voice 1 in measure 10
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + u"staveSharing_23.mscx");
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
    ASSERT_EQ(originParts.size(), 3);

    const track_idx_t origin1 = staff2track(originParts.at(0)->staff(0)->idx());
    const track_idx_t shared1 = staff2track(sharedPart->staff(0)->idx());

    Measure* m10 = score->crMeasure(9);
    ASSERT_TRUE(m10);
    Segment* seg = m10->first(SegmentType::ChordRest);
    ASSERT_TRUE(seg);
    const EngravingItem* originDynamic = seg->findAnnotation(ElementType::DYNAMIC, origin1, origin1);
    const EngravingItem* sharedDynamic = seg->findAnnotation(ElementType::DYNAMIC, shared1, shared1);
    ASSERT_TRUE(originDynamic && sharedDynamic);
    ASSERT_EQ(originDynamic->getProperty(Pid::VOICE_ASSIGNMENT).value<VoiceAssignment>(), VoiceAssignment::ALL_VOICE_IN_INSTRUMENT);

    // [THEN] Flute 1 has the stave to itself, so the shared dynamic keeps the voice settings and placement of the origin dynamic
    EXPECT_EQ(sharedDynamic->getProperty(Pid::VOICE_ASSIGNMENT).value<VoiceAssignment>(), VoiceAssignment::ALL_VOICE_IN_INSTRUMENT);
    EXPECT_EQ(sharedDynamic->placement(), originDynamic->placement());

    // [THEN] The score should not be corrupt
    EXPECT_TRUE(score->sanityCheck());
    delete score;
}

TEST_F(Engraving_StaveSharingTests, testUserTrackMapWithMultipleVoices)
{
    // [GIVEN] 3 flutes, with flute 1 having notes in voices 1 and 2 in measure 4, and stave sharing enabled
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + u"staveSharing_23.mscx");
    ASSERT_TRUE(score);
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Enable stave sharing"), [&](Transaction& tx) {
        EditStaveSharing::toggleStaveSharing(tx, score, true);
    });
    score->doLayout();

    SharedPart* sharedPart = nullptr;
    std::vector<Part*> originParts;
    collectSharedAndOriginParts(score, &sharedPart, originParts);
    ASSERT_TRUE(checkSharedPartExist(sharedPart, originParts));
    ASSERT_EQ(originParts.size(), 3);

    const staff_idx_t originStaff1 = originParts.at(0)->staff(0)->idx();
    const track_idx_t origin1 = staff2track(originStaff1);
    const track_idx_t origin2 = staff2track(originParts.at(1)->staff(0)->idx());
    const track_idx_t origin3 = staff2track(originParts.at(2)->staff(0)->idx());
    const staff_idx_t sharedStaff1 = sharedPart->staff(0)->idx();
    const staff_idx_t sharedStaff2 = sharedPart->staff(1)->idx();
    const track_idx_t shared1 = staff2track(sharedStaff1);
    const track_idx_t shared2 = staff2track(sharedStaff2);

    Measure* m4 = score->crMeasure(3);
    ASSERT_TRUE(m4);
    Segment* seg = m4->first(SegmentType::ChordRest);
    ASSERT_TRUE(seg);

    // Sets a user track map for measure 4 only: adding the change also adds a reset at the start of measure 5
    auto setUserTrackMap = [&](const SharedTrackMap& userTrackMap) {
        score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Stave sharing tests"), [&](Transaction& tx) {
            // Layout stores a computed state at the start of each system, so check for a user state
            const std::optional<StaveSharingState> existingState = sharedPart->exactStaveSharingStateAtTick(m4->tick());
            if (!existingState || !existingState->isUserModified()) {
                EditStaveSharing::addStaveSharingChange(tx, seg, sharedPart, false);
            }
            for (const auto& [originTrack, sharedTrack] : userTrackMap) {
                EditStaveSharing::setTrackMapping(tx, seg, sharedPart, originTrack, sharedTrack);
            }
        });
        score->doLayout();
    };

    // [WHEN] A user track map puts flute 2 on the same stave as flute 1
    setUserTrackMap({ { origin1, shared1 }, { origin2, staff2track(sharedStaff1, 1) }, { origin3, shared2 } });

    // [THEN] The user track map is invalid, and the computed map is used
    std::optional<StaveSharingState> state = sharedPart->exactStaveSharingStateAtTick(m4->tick());
    ASSERT_TRUE(state && state->userTrackMap());
    EXPECT_FALSE(state->isUserMapValid());
    const SharedTrackMap computedTrackMap = {
        { origin1, shared1 },
        { staff2track(originStaff1, 1), staff2track(sharedStaff1, 1) },
        { staff2track(originStaff1, 2), staff2track(sharedStaff1, 2) },
        { staff2track(originStaff1, 3), staff2track(sharedStaff1, 3) },
        { origin2, shared2 },
        { origin3, shared2 },
    };
    EXPECT_EQ(state->sharedTrackMap(), computedTrackMap) << dump(state->sharedTrackMap());

    // [WHEN] A user track map puts flute 1 alone on the second shared stave
    const SharedTrackMap userTrackMap = { { origin1, shared2 }, { origin2, shared1 }, { origin3, shared1 } };
    setUserTrackMap(userTrackMap);

    // [THEN] The user track map is valid, only maps voice 1 of each flute, and the other voices of flute 1 follow it
    state = sharedPart->exactStaveSharingStateAtTick(m4->tick());
    ASSERT_TRUE(state && state->userTrackMap());
    EXPECT_TRUE(state->isUserMapValid());
    EXPECT_EQ(state->userTrackMap().value(), userTrackMap) << dump(state->userTrackMap().value());
    const SharedTrackMap expectedTrackMap = {
        { origin1, shared2 },
        { staff2track(originStaff1, 1), staff2track(sharedStaff2, 1) },
        { staff2track(originStaff1, 2), staff2track(sharedStaff2, 2) },
        { staff2track(originStaff1, 3), staff2track(sharedStaff2, 3) },
        { origin2, shared1 },
        { origin3, shared1 },
    };
    EXPECT_EQ(state->sharedTrackMap(), expectedTrackMap) << dump(state->sharedTrackMap());
    EXPECT_EQ(chordPitchesInMeasure(m4, shared2), (std::vector<int> { 72 }));
    EXPECT_EQ(chordPitchesInMeasure(m4, staff2track(sharedStaff2, 1)), (std::vector<int> { 60 }));
    EXPECT_EQ(chordPitchesInMeasure(m4, shared1), (std::vector<int> { 65, 69 }));

    // [THEN] The score should not be corrupt
    EXPECT_TRUE(score->sanityCheck());
    delete score;
}

TEST_F(Engraving_StaveSharingTests, testUserTrackMapInvalidInLaterSystemIsInvalid)
{
    // [GIVEN] 3 flutes, playing single notes in one voice each in measure 9, with flute 1 in two voices in measure 10
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + u"staveSharing_23.mscx");
    ASSERT_TRUE(score);
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Enable stave sharing"), [&](Transaction& tx) {
        EditStaveSharing::toggleStaveSharing(tx, score, true);
    });
    score->doLayout();

    SharedPart* sharedPart = nullptr;
    std::vector<Part*> originParts;
    collectSharedAndOriginParts(score, &sharedPart, originParts);
    ASSERT_TRUE(checkSharedPartExist(sharedPart, originParts));
    ASSERT_EQ(originParts.size(), 3);

    const track_idx_t origin1 = staff2track(originParts.at(0)->staff(0)->idx());
    const track_idx_t origin2 = staff2track(originParts.at(1)->staff(0)->idx());
    const track_idx_t origin3 = staff2track(originParts.at(2)->staff(0)->idx());
    const track_idx_t shared1 = staff2track(sharedPart->staff(0)->idx());
    const track_idx_t shared1Voice2 = staff2track(sharedPart->staff(0)->idx(), 1);
    const track_idx_t shared2 = staff2track(sharedPart->staff(1)->idx());

    // [WHEN] A user track map from measure 9 to the end of the score puts flute 2 on the same stave as flute 1.
    // This is valid in measure 9, but not in measure 10, where flute 1 has two voices
    Measure* m9 = score->crMeasure(8);
    ASSERT_TRUE(m9);
    setUserTrackMapToEndOfScore(score, sharedPart, m9, { { origin1, shared1 }, { origin2, shared1Voice2 }, { origin3, shared2 } });

    // [THEN] The change is invalid, so measure 9 uses the computed map, combining all three flutes into one voice
    std::optional<StaveSharingState> state = sharedPart->exactStaveSharingStateAtTick(m9->tick());
    ASSERT_TRUE(state && state->userTrackMap());
    EXPECT_FALSE(state->isUserMapValid());
    const SharedTrackMap computedTrackMap = { { origin1, shared1 }, { origin2, shared1 }, { origin3, shared1 } };
    EXPECT_EQ(state->sharedTrackMap(), computedTrackMap) << dump(state->sharedTrackMap());
    EXPECT_EQ(chordPitchesInMeasure(m9, shared1), (std::vector<int> { 65, 69, 72 }));

    // [THEN] The score should not be corrupt
    EXPECT_TRUE(score->sanityCheck());
    delete score;
}

TEST_F(Engraving_StaveSharingTests, testUserTrackMapInvalidInFirstSystemStaysInvalid)
{
    // [GIVEN] 3 flutes, with flute 1 in two voices in measure 4, and the same chord in all three flutes in measure 5
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + u"staveSharing_23.mscx");
    ASSERT_TRUE(score);
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Enable stave sharing"), [&](Transaction& tx) {
        EditStaveSharing::toggleStaveSharing(tx, score, true);
    });
    score->doLayout();

    SharedPart* sharedPart = nullptr;
    std::vector<Part*> originParts;
    collectSharedAndOriginParts(score, &sharedPart, originParts);
    ASSERT_TRUE(checkSharedPartExist(sharedPart, originParts));
    ASSERT_EQ(originParts.size(), 3);

    const track_idx_t origin1 = staff2track(originParts.at(0)->staff(0)->idx());
    const track_idx_t origin2 = staff2track(originParts.at(1)->staff(0)->idx());
    const track_idx_t origin3 = staff2track(originParts.at(2)->staff(0)->idx());
    const track_idx_t shared1 = staff2track(sharedPart->staff(0)->idx());
    const track_idx_t shared2 = staff2track(sharedPart->staff(1)->idx());
    const track_idx_t shared3 = staff2track(sharedPart->staff(2)->idx());

    // [WHEN] A user track map from measure 4 to the end of the score puts flutes 1 and 2 in the same voice,
    // which is invalid in measure 4, where flute 1 has two voices
    Measure* m4 = score->crMeasure(3);
    ASSERT_TRUE(m4);
    setUserTrackMapToEndOfScore(score, sharedPart, m4, { { origin1, shared1 }, { origin2, shared1 }, { origin3, shared2 } });

    std::optional<StaveSharingState> state = sharedPart->exactStaveSharingStateAtTick(m4->tick());
    ASSERT_TRUE(state && state->userTrackMap());
    EXPECT_FALSE(state->isUserMapValid());

    // [THEN] Later systems don't use the user track map either: measure 5 uses its computed map, with each chord in its own voice
    Measure* m5 = score->crMeasure(4);
    ASSERT_TRUE(m5);
    const SharedTrackMap& m5TrackMap = sharedPart->staveSharingStateAtTick(m5->tick()).sharedTrackMap();
    const SharedTrackMap expectedM5TrackMap = { { origin1, shared1 }, { origin2, shared2 }, { origin3, shared3 } };
    EXPECT_EQ(m5TrackMap, expectedM5TrackMap) << dump(m5TrackMap);

    // [THEN] The user change is still invalid after measure 5 has been laid out
    state = sharedPart->exactStaveSharingStateAtTick(m4->tick());
    ASSERT_TRUE(state);
    EXPECT_FALSE(state->isUserMapValid());

    // [THEN] The score should not be corrupt
    EXPECT_TRUE(score->sanityCheck());
    delete score;
}

TEST_F(Engraving_StaveSharingTests, testEditInLaterSystemInvalidatesUserTrackMap)
{
    // [GIVEN] 2 flutes in unison from measure 3 to the end of the score, with each measure on its own system
    MasterScore* score = readFlutesInUnisonFromMeasure3();
    ASSERT_TRUE(score);

    SharedPart* sharedPart = nullptr;
    std::vector<Part*> originParts;
    collectSharedAndOriginParts(score, &sharedPart, originParts);
    ASSERT_TRUE(checkSharedPartExist(sharedPart, originParts));
    ASSERT_EQ(originParts.size(), 2);

    const track_idx_t origin1 = staff2track(originParts.at(0)->staff(0)->idx());
    const track_idx_t origin2 = staff2track(originParts.at(1)->staff(0)->idx());
    const track_idx_t shared1 = staff2track(sharedPart->staff(0)->idx());

    Measure* m3 = score->crMeasure(2);
    Measure* m4 = score->crMeasure(3);
    Measure* m5 = score->crMeasure(4);
    ASSERT_TRUE(m3 && m4 && m5);

    // [GIVEN] A user track map from measure 3 to the end of the score puts both flutes in the same voice, which is valid
    const SharedTrackMap userTrackMap = { { origin1, shared1 }, { origin2, shared1 } };
    setUserTrackMapToEndOfScore(score, sharedPart, m3, userTrackMap);

    std::optional<StaveSharingState> state = sharedPart->exactStaveSharingStateAtTick(m3->tick());
    ASSERT_TRUE(state && state->userTrackMap());
    ASSERT_TRUE(state->isUserMapValid());
    ASSERT_EQ(sharedPart->staveSharingStateAtTick(m5->tick()).sharedTrackMap(), userTrackMap)
        << dump(sharedPart->staveSharingStateAtTick(m5->tick()).sharedTrackMap());

    // [WHEN] Flute 2's first note in measure 5 is lengthened to a half note.
    // Layout of an edit starts one measure earlier, so this lays out from measure 4's system, after the user change's system
    ChordRest* cr = m5->findChordRest(m5->tick(), origin2);
    ASSERT_TRUE(cr && cr->isChord());
    score->startCmd(muse::TranslatableString::untranslatable("Change note duration"));
    score->changeCRlen(cr, TDuration(DurationType::V_HALF));
    score->endCmd();

    // [THEN] The user change should be invalid, as the flutes no longer have the same rhythm in measure 5
    state = sharedPart->exactStaveSharingStateAtTick(m3->tick());
    ASSERT_TRUE(state);
    EXPECT_FALSE(state->isUserMapValid());

    // [THEN] Measure 5 should use a computed track map, with the flutes in different voices
    const SharedTrackMap& m5TrackMap = sharedPart->staveSharingStateAtTick(m5->tick()).sharedTrackMap();
    EXPECT_NE(muse::value(m5TrackMap, origin1, muse::nidx), muse::value(m5TrackMap, origin2, muse::nidx)) << dump(m5TrackMap);
    expectMirroredOnSharedTracks(m5, m5TrackMap);
    EXPECT_TRUE(score->sanityCheck());

    // [WHEN] The edit is undone
    score->undoRedo(true, nullptr);

    // [THEN] The user change should be valid again, and used in measures 4 and 5, with no computed states left after it
    state = sharedPart->exactStaveSharingStateAtTick(m3->tick());
    ASSERT_TRUE(state);
    EXPECT_TRUE(state->isUserMapValid());
    EXPECT_FALSE(sharedPart->exactStaveSharingStateAtTick(m4->tick()));
    EXPECT_FALSE(sharedPart->exactStaveSharingStateAtTick(m5->tick()));
    EXPECT_EQ(sharedPart->staveSharingStateAtTick(m5->tick()).sharedTrackMap(), userTrackMap)
        << dump(sharedPart->staveSharingStateAtTick(m5->tick()).sharedTrackMap());

    // [THEN] The score should not be corrupt
    EXPECT_TRUE(score->sanityCheck());
    delete score;
}

TEST_F(Engraving_StaveSharingTests, testEditInLaterSystemKeepsUserTrackMapValid)
{
    // [GIVEN] 2 flutes in unison from measure 3 to the end of the score, with each measure on its own system
    MasterScore* score = readFlutesInUnisonFromMeasure3();
    ASSERT_TRUE(score);

    SharedPart* sharedPart = nullptr;
    std::vector<Part*> originParts;
    collectSharedAndOriginParts(score, &sharedPart, originParts);
    ASSERT_TRUE(checkSharedPartExist(sharedPart, originParts));
    ASSERT_EQ(originParts.size(), 2);

    const track_idx_t origin1 = staff2track(originParts.at(0)->staff(0)->idx());
    const track_idx_t origin2 = staff2track(originParts.at(1)->staff(0)->idx());
    const track_idx_t shared1 = staff2track(sharedPart->staff(0)->idx());

    Measure* m3 = score->crMeasure(2);
    Measure* m5 = score->crMeasure(4);
    ASSERT_TRUE(m3 && m5);

    // [GIVEN] A valid user track map from measure 3 to the end of the score puts both flutes in the same voice
    const SharedTrackMap userTrackMap = { { origin1, shared1 }, { origin2, shared1 } };
    setUserTrackMapToEndOfScore(score, sharedPart, m3, userTrackMap);
    ASSERT_TRUE(sharedPart->staveSharingStateAtTick(m3->tick()).isUserMapValid());

    // [WHEN] Flute 2's first note in measure 5 is lowered, keeping the same rhythm
    const ChordRest* cr = m5->findChordRest(m5->tick(), origin2);
    ASSERT_TRUE(cr && cr->isChord());
    score->startCmd(muse::TranslatableString::untranslatable("Change pitch"));
    score->setNoteRest(cr->segment(), origin2, NoteVal(72), Fraction(1, 4));
    score->endCmd();

    // [THEN] The user change should still be valid, and used in measure 5, which shows both notes as a chord
    const StaveSharingState& state = sharedPart->staveSharingStateAtTick(m3->tick());
    EXPECT_TRUE(state.isUserMapValid());
    EXPECT_EQ(sharedPart->staveSharingStateAtTick(m5->tick()).sharedTrackMap(), userTrackMap)
        << dump(sharedPart->staveSharingStateAtTick(m5->tick()).sharedTrackMap());
    EXPECT_EQ(chordPitchesInMeasure(m5, shared1), (std::vector<int> { 72, 77 }));

    // [THEN] The score should not be corrupt
    EXPECT_TRUE(score->sanityCheck());
    delete score;
}

TEST_F(Engraving_StaveSharingTests, testVoiceAddedInLaterSystemUpdatesUserTrackMap)
{
    // [GIVEN] 2 flutes in unison from measure 3 to the end of the score, with each measure on its own system
    MasterScore* score = readFlutesInUnisonFromMeasure3();
    ASSERT_TRUE(score);

    SharedPart* sharedPart = nullptr;
    std::vector<Part*> originParts;
    collectSharedAndOriginParts(score, &sharedPart, originParts);
    ASSERT_TRUE(checkSharedPartExist(sharedPart, originParts));
    ASSERT_EQ(originParts.size(), 2);

    const staff_idx_t originStaff1 = originParts.at(0)->staff(0)->idx();
    const track_idx_t origin1 = staff2track(originStaff1);
    const track_idx_t origin1Voice2 = staff2track(originStaff1, 1);
    const track_idx_t origin2 = staff2track(originParts.at(1)->staff(0)->idx());
    const staff_idx_t sharedStaff1 = sharedPart->staff(0)->idx();
    const track_idx_t shared1 = staff2track(sharedStaff1);
    const track_idx_t shared1Voice2 = staff2track(sharedStaff1, 1);
    const track_idx_t shared2 = staff2track(sharedPart->staff(1)->idx());

    Measure* m3 = score->crMeasure(2);
    Measure* m5 = score->crMeasure(4);
    ASSERT_TRUE(m3 && m5);

    // [GIVEN] A valid user track map from measure 3 to the end of the score puts the flutes on separate staves
    const SharedTrackMap userTrackMap = { { origin1, shared1 }, { origin2, shared2 } };
    setUserTrackMapToEndOfScore(score, sharedPart, m3, userTrackMap);
    ASSERT_TRUE(sharedPart->staveSharingStateAtTick(m3->tick()).isUserMapValid());
    ASSERT_EQ(sharedPart->staveSharingStateAtTick(m5->tick()).sharedTrackMap(), userTrackMap)
        << dump(sharedPart->staveSharingStateAtTick(m5->tick()).sharedTrackMap());

    // [WHEN] A note is added in voice 2 of flute 1 in measure 5
    score->startCmd(muse::TranslatableString::untranslatable("Add note"));
    score->setNoteRest(m5->first(SegmentType::ChordRest), origin1Voice2, NoteVal(72), Fraction(1, 4));
    score->endCmd();

    // [THEN] The user change should still be valid, with flute 1's voice 2 mapped to voice 2 of its shared stave
    EXPECT_TRUE(sharedPart->staveSharingStateAtTick(m3->tick()).isUserMapValid());
    const SharedTrackMap& m5TrackMap = sharedPart->staveSharingStateAtTick(m5->tick()).sharedTrackMap();
    EXPECT_EQ(muse::value(m5TrackMap, origin1Voice2, muse::nidx), shared1Voice2) << dump(m5TrackMap);
    expectMirroredOnSharedTracks(m5, m5TrackMap);
    EXPECT_TRUE(score->sanityCheck());

    // [WHEN] The edit is undone
    score->undoRedo(true, nullptr);

    // [THEN] The user change should be back to the flutes' first voices only
    EXPECT_TRUE(sharedPart->staveSharingStateAtTick(m3->tick()).isUserMapValid());
    EXPECT_EQ(sharedPart->staveSharingStateAtTick(m5->tick()).sharedTrackMap(), userTrackMap)
        << dump(sharedPart->staveSharingStateAtTick(m5->tick()).sharedTrackMap());

    // [THEN] The score should not be corrupt
    EXPECT_TRUE(score->sanityCheck());
    delete score;
}

TEST_F(Engraving_StaveSharingTests, testAddingChangeInLaterSystemRechecksPreviousChange)
{
    // [GIVEN] 2 flutes in unison from measure 3 to the end of the score, with each measure on its own system
    MasterScore* score = readFlutesInUnisonFromMeasure3();
    ASSERT_TRUE(score);

    SharedPart* sharedPart = nullptr;
    std::vector<Part*> originParts;
    collectSharedAndOriginParts(score, &sharedPart, originParts);
    ASSERT_TRUE(checkSharedPartExist(sharedPart, originParts));
    ASSERT_EQ(originParts.size(), 2);

    const track_idx_t origin1 = staff2track(originParts.at(0)->staff(0)->idx());
    const track_idx_t origin2 = staff2track(originParts.at(1)->staff(0)->idx());
    const track_idx_t shared1 = staff2track(sharedPart->staff(0)->idx());

    Measure* m3 = score->crMeasure(2);
    Measure* m4 = score->crMeasure(3);
    Measure* m5 = score->crMeasure(4);
    ASSERT_TRUE(m3 && m4 && m5);

    // [GIVEN] Flute 2's first note in measure 5 is a half note, so the flutes have different rhythms there
    ChordRest* cr = m5->findChordRest(m5->tick(), origin2);
    ASSERT_TRUE(cr && cr->isChord());
    score->startCmd(muse::TranslatableString::untranslatable("Change note duration"));
    score->changeCRlen(cr, TDuration(DurationType::V_HALF));
    score->endCmd();
    score->doLayout();

    // [GIVEN] A user track map from measure 3 to the end of the score puts both flutes in the same voice,
    // which is invalid because of measure 5
    const SharedTrackMap userTrackMap = { { origin1, shared1 }, { origin2, shared1 } };
    setUserTrackMapToEndOfScore(score, sharedPart, m3, userTrackMap);
    ASSERT_FALSE(sharedPart->staveSharingStateAtTick(m3->tick()).isUserMapValid());

    // [WHEN] A reset is added at the start of measure 5, so the user change only applies to measures 3 and 4.
    // This lays out from measure 4's system, after the user change's system
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Add reset"), [&](Transaction& tx) {
        EditStaveSharing::addStaveSharingChange(tx, m5->first(SegmentType::ChordRest), sharedPart, true);
    });

    // [THEN] The user change should now be valid, and used in measures 3 and 4 with no computed states after it
    std::optional<StaveSharingState> state = sharedPart->exactStaveSharingStateAtTick(m3->tick());
    ASSERT_TRUE(state);
    EXPECT_TRUE(state->isUserMapValid());
    EXPECT_EQ(state->sharedTrackMap(), userTrackMap) << dump(state->sharedTrackMap());
    EXPECT_FALSE(sharedPart->exactStaveSharingStateAtTick(m4->tick()));
    expectMirroredOnSharedTracks(m4, userTrackMap);
    EXPECT_TRUE(score->sanityCheck());

    // [WHEN] Adding the reset is undone
    score->undoRedo(true, nullptr);

    // [THEN] The user change should be invalid again, with computed states after it
    EXPECT_FALSE(sharedPart->staveSharingStateAtTick(m3->tick()).isUserMapValid());
    const std::optional<StaveSharingState> m4State = sharedPart->exactStaveSharingStateAtTick(m4->tick());
    ASSERT_TRUE(m4State);
    EXPECT_FALSE(m4State->isUserModified());
    const SharedTrackMap& m5TrackMap = sharedPart->staveSharingStateAtTick(m5->tick()).sharedTrackMap();
    EXPECT_NE(muse::value(m5TrackMap, origin1, muse::nidx), muse::value(m5TrackMap, origin2, muse::nidx)) << dump(m5TrackMap);
    expectMirroredOnSharedTracks(m5, m5TrackMap);

    // [THEN] The score should not be corrupt
    EXPECT_TRUE(score->sanityCheck());
    delete score;
}
