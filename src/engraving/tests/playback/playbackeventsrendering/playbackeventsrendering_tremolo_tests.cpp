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

#include "playbackeventsrenderingtests.h"

using namespace mu::engraving;
using namespace muse;
using namespace muse::mpe;

/**
 * @brief PlaybackEventsRendererTests_Single_Note_Tremolo
 * @details In this case we're gonna render a simple piece of score with a single measure,
 *          which starts with the F4 half note marked by the 8-th Tremolo articulation
 */
TEST_F(Engraving_PlaybackEventsRendererTests, Single_Note_Tremolo)
{
    // [GIVEN] Simple piece of score (piano, 4/4, 120 bpm, Treble Cleff)
    Score* score = ScoreRW::readScore(PLAYBACK_EVENTS_RENDERING_DIR + "single_note_tremolo/single_note_tremolo.mscx");

    Measure* firstMeasure = score->firstMeasure();
    ASSERT_TRUE(firstMeasure);

    Segment* firstSegment = firstMeasure->segments().firstCRSegment();
    ASSERT_TRUE(firstSegment);

    ChordRest* chord = firstSegment->nextChordRest(0);
    ASSERT_TRUE(chord);

    // [GIVEN] Expected disclosure
    int expectedSubNotesCount = 4;

    std::vector<duration_t> expectedDurations = {
        QUAVER_NOTE_DURATION,
        QUAVER_NOTE_DURATION,
        QUAVER_NOTE_DURATION,
        QUAVER_NOTE_DURATION
    };

    std::vector<pitch_level_t> expectedPitches = {
        pitchLevel(PitchClass::F, 4),
        pitchLevel(PitchClass::F, 4),
        pitchLevel(PitchClass::F, 4),
        pitchLevel(PitchClass::F, 4)
    };

    // [GIVEN] Fulfill articulations profile with dummy patterns
    m_defaultProfile->setPattern(ArticulationType::Tremolo8th, m_dummyPattern);

    // [GIVEN] Dummy context
    PlaybackContextPtr ctx = std::make_shared<PlaybackContext>(score);

    // [WHEN] Request to render a chord
    PlaybackEventsMap result;
    m_renderer.render(chord, 0, m_defaultProfile, ctx, result);

    for (const auto& pair : result) {
        // [THEN] We expect that rendered note events number will match expectations
        EXPECT_EQ(pair.second.size(), expectedSubNotesCount);

        for (size_t i = 0; i < pair.second.size(); ++i) {
            const mpe::NoteEvent& noteEvent = std::get<mpe::NoteEvent>(pair.second.at(i));

            // [THEN] We expect that each note event has only one articulation applied
            EXPECT_EQ(noteEvent.expressionCtx().articulations.size(), 1);
            EXPECT_TRUE(noteEvent.expressionCtx().articulations.contains(ArticulationType::Tremolo8th));

            // [THEN] We expect that each sub-note has expected duration
            EXPECT_EQ(noteEvent.arrangementCtx().nominalDuration, expectedDurations.at(i));

            // [THEN] We expect that each note event will match expected pitch disclosure
            EXPECT_EQ(noteEvent.pitchCtx().nominalPitchLevel, expectedPitches.at(i));
        }
    }
}

/**
 * @brief PlaybackEventsRendererTests_Single_Note_Tremolo_OnTiedNote
 * @details In this case we're gonna render a simple piece of score with 3 measures,
 *          which starts with an A4 half note tied to another A4 half note marked by the 32nd Tremolo articulation
 */
TEST_F(Engraving_PlaybackEventsRendererTests, Single_Note_Tremolo_OnTiedNote)
{
    // [GIVEN] Simple piece of score (violin, 4/4, 120 bpm, Treble Cleff)
    Score* score = ScoreRW::readScore(
        PLAYBACK_EVENTS_RENDERING_DIR + "single_note_tremolo_on_tied_note/single_note_tremolo_on_tied_note.mscx");
    ASSERT_TRUE(score);

    // [GIVEN] Fulfill articulations profile with dummy patterns
    m_defaultProfile->setPattern(ArticulationType::Standard, m_dummyPattern);
    m_defaultProfile->setPattern(ArticulationType::Tremolo32nd, m_dummyPattern);

    // [GIVEN] Dummy context
    PlaybackContextPtr ctx = std::make_shared<PlaybackContext>(score);

    // [GIVEN] Chord of the 1st tied note (without tremolo)
    const Chord* chord = findChord(score, 1920);
    ASSERT_TRUE(chord);
    ASSERT_EQ(chord->notes().size(), 1);

    const Note* firstTiedNote = chord->notes().front();
    ASSERT_TRUE(firstTiedNote->tieFor());
    ASSERT_FALSE(firstTiedNote->tieBack());

    // [WHEN] Request to render the 1st chord
    PlaybackEventsMap result;
    m_renderer.render(chord, 0, m_defaultProfile, ctx, result);

    // [THEN] Note event has normal duration and standard articulation (no tremolo)
    ASSERT_EQ(result.size(), 1);
    ASSERT_EQ(result.begin()->second.size(), 1);
    mpe::NoteEvent resultingNoteEvent = std::get<mpe::NoteEvent>(result.begin()->second.at(0));
    EXPECT_EQ(resultingNoteEvent.expressionCtx().articulations.size(), 1);
    EXPECT_TRUE(resultingNoteEvent.expressionCtx().articulations.contains(ArticulationType::Standard));
    EXPECT_EQ(resultingNoteEvent.pitchCtx().nominalPitchLevel, pitchLevel(PitchClass::A, 4));
    EXPECT_EQ(resultingNoteEvent.arrangementCtx().nominalDuration, HALF_NOTE_DURATION);

    // [GIVEN] Chord of the 2nd tied note (with tremolo)
    chord = findChord(score, 2880);
    ASSERT_TRUE(chord);
    ASSERT_EQ(chord->notes().size(), 1);

    const Note* lastTiedNote = chord->notes().front();
    ASSERT_TRUE(lastTiedNote->tieBack());
    ASSERT_FALSE(lastTiedNote->tieFor());

    // [WHEN] Request to render the 2nd chord
    result.clear();
    m_renderer.render(chord, 0, m_defaultProfile, ctx, result);

    constexpr int expectedSubNotesCount = 16;
    constexpr mpe::duration_t expectedDuration = HALF_NOTE_DURATION / expectedSubNotesCount;

    for (const auto& pair : result) {
        // [THEN] We expect that rendered note events number will match expectations
        EXPECT_EQ(pair.second.size(), expectedSubNotesCount);

        for (size_t i = 0; i < pair.second.size(); ++i) {
            const mpe::NoteEvent& noteEvent = std::get<mpe::NoteEvent>(pair.second.at(i));

            // [THEN] We expect that each note event has only one articulation applied
            EXPECT_EQ(noteEvent.expressionCtx().articulations.size(), 1);
            EXPECT_TRUE(noteEvent.expressionCtx().articulations.contains(ArticulationType::Tremolo32nd));

            // [THEN] We expect that each sub-note has expected duration
            EXPECT_EQ(noteEvent.arrangementCtx().nominalDuration, expectedDuration);

            // [THEN] We expect that each note event will match expected pitch disclosure
            EXPECT_EQ(noteEvent.pitchCtx().nominalPitchLevel, pitchLevel(PitchClass::A, 4));
        }
    }

    delete score;
}

/**
 * @brief PlaybackEventsRendererTests_Single_Note_Tremolo_OnTiedNote_PlaybackDisabled
 * @details This test verifies that tied notes with tremolo markings are NOT rendered
 *          when the tremolo's playTremolo setting is disabled (false).
 *          This is the fix for issue #30858 - preventing double playback when tremolo is disabled.
 */
TEST_F(Engraving_PlaybackEventsRendererTests, Single_Note_Tremolo_OnTiedNote_PlaybackDisabled)
{
    // [GIVEN] Simple piece of score (violin, 4/4, 120 bpm, Treble Cleff)
    Score* score = ScoreRW::readScore(
        PLAYBACK_EVENTS_RENDERING_DIR + "single_note_tremolo_on_tied_note/single_note_tremolo_on_tied_note.mscx");
    ASSERT_TRUE(score);

    // [GIVEN] Find the chord with tremolo and disable tremolo playback
    const Chord* chord = findChord(score, 2880);  // Chord with tremolo
    ASSERT_TRUE(chord);
    ASSERT_EQ(chord->notes().size(), 1);

    const Note* lastTiedNote = chord->notes().front();
    ASSERT_TRUE(lastTiedNote->tieBack());
    ASSERT_FALSE(lastTiedNote->tieFor());

    // [GIVEN] Disable tremolo playback - this simulates the user unchecking "Play tremolo"
    TremoloSingleChord* tremoloSingle = chord->tremoloSingleChord();
    TremoloTwoChord* tremoloTwo = chord->tremoloTwoChord();

    if (tremoloSingle) {
        tremoloSingle->setPlayTremolo(false);
    }
    if (tremoloTwo) {
        tremoloTwo->setPlayTremolo(false);
    }

    // [GIVEN] Fulfill articulations profile with dummy patterns
    m_defaultProfile->setPattern(ArticulationType::Standard, m_dummyPattern);
    m_defaultProfile->setPattern(ArticulationType::Tremolo32nd, m_dummyPattern);

    // [GIVEN] Dummy context
    PlaybackContextPtr ctx = std::make_shared<PlaybackContext>(score);

    // [GIVEN] First tied note (without tremolo) - should render normally
    const Chord* firstChord = findChord(score, 1920);
    ASSERT_TRUE(firstChord);
    ASSERT_EQ(firstChord->notes().size(), 1);

    const Note* firstTiedNote = firstChord->notes().front();
    ASSERT_TRUE(firstTiedNote->tieFor());
    ASSERT_FALSE(firstTiedNote->tieBack());

    // [WHEN] Request to render the first chord (without tremolo)
    PlaybackEventsMap result;
    m_renderer.render(firstChord, 0, m_defaultProfile, ctx, result);

    // [THEN] First note renders normally (standard articulation)
    ASSERT_EQ(result.size(), 1);
    ASSERT_EQ(result.begin()->second.size(), 1);
    mpe::NoteEvent firstNoteEvent = std::get<mpe::NoteEvent>(result.begin()->second.at(0));
    EXPECT_EQ(firstNoteEvent.expressionCtx().articulations.size(), 1);
    EXPECT_TRUE(firstNoteEvent.expressionCtx().articulations.contains(ArticulationType::Standard));
    EXPECT_EQ(firstNoteEvent.pitchCtx().nominalPitchLevel, pitchLevel(PitchClass::A, 4));
    EXPECT_EQ(firstNoteEvent.arrangementCtx().nominalDuration, WHOLE_NOTE_DURATION);  // Full note, not half note

    // [WHEN] Request to render the second chord (with tremolo disabled)
    result.clear();
    m_renderer.render(chord, 0, m_defaultProfile, ctx, result);

    // [THEN] Since tremolo playback is disabled, this should NOT render the tied note
    // This verifies that our fix prevents double playback when playTremolo = false
    EXPECT_EQ(result.size(), 0);  // No events should be rendered for disabled tremolo on tied note

    delete score;
}

/**
 * @brief PlaybackEventsRendererTests_Single_Chord_Tremolo
 * @details In this case we're gonna render a simple piece of score with a single measure,
 *          which starts with the F4+A4+C5 quarter notes chord marked by the 16-th Tremolo articulation
 */
TEST_F(Engraving_PlaybackEventsRendererTests, Single_Chord_Tremolo)
{
    // [GIVEN] Simple piece of score (piano, 4/4, 120 bpm, Treble Cleff)
    Score* score = ScoreRW::readScore(PLAYBACK_EVENTS_RENDERING_DIR + "single_chord_tremolo/single_chord_tremolo.mscx");

    Measure* firstMeasure = score->firstMeasure();
    ASSERT_TRUE(firstMeasure);

    Segment* firstSegment = firstMeasure->segments().firstCRSegment();
    ASSERT_TRUE(firstSegment);

    ChordRest* chord = firstSegment->nextChordRest(0);
    ASSERT_TRUE(chord);

    // [GIVEN] Expected disclosure
    int expectedChordsCount = 4;
    int expectedSubNotesCount = 3;

    std::vector<duration_t> expectedDurations = {
        SEMI_QUAVER_NOTE_DURATION,
        SEMI_QUAVER_NOTE_DURATION,
        SEMI_QUAVER_NOTE_DURATION,
        SEMI_QUAVER_NOTE_DURATION
    };

    std::vector<pitch_level_t> expectedPitches = {
        pitchLevel(PitchClass::F, 4),
        pitchLevel(PitchClass::A, 4),
        pitchLevel(PitchClass::C, 5)
    };

    // [GIVEN] Fulfill articulations profile with dummy patterns
    m_defaultProfile->setPattern(ArticulationType::Tremolo16th, m_dummyPattern);

    // [GIVEN] Dummy context
    PlaybackContextPtr ctx = std::make_shared<PlaybackContext>(score);

    // [WHEN] Request to render a chord
    PlaybackEventsMap result;
    m_renderer.render(chord, 0, m_defaultProfile, ctx, result);

    // [THEN] We expect that rendered note events number will match expectations
    EXPECT_EQ(result.begin()->second.size(), expectedChordsCount * expectedSubNotesCount);

    for (int chordIdx = 0; chordIdx < expectedChordsCount; ++chordIdx) {
        for (int noteIdx = 0; noteIdx < expectedSubNotesCount; ++noteIdx) {
            int eventIdx = (chordIdx * expectedSubNotesCount) + noteIdx;

            const mpe::NoteEvent& noteEvent = std::get<mpe::NoteEvent>(result.begin()->second.at(eventIdx));

            // [THEN] We expect that each note event has only one articulation applied
            EXPECT_EQ(noteEvent.expressionCtx().articulations.size(), 1);
            EXPECT_TRUE(noteEvent.expressionCtx().articulations.contains(ArticulationType::Tremolo16th));

            // [THEN] We expect that each sub-note has expected duration
            EXPECT_EQ(noteEvent.arrangementCtx().nominalDuration, expectedDurations.at(chordIdx));

            // [THEN] We expect that each note event will match expected pitch disclosure
            EXPECT_EQ(noteEvent.pitchCtx().nominalPitchLevel, expectedPitches.at(noteIdx));
        }
    }
}

/**
 * @brief PlaybackEventsRendererTests_Single_Chord_Tremolo_TiedNotes
 * @details In this case we're gonna render a simple piece of score with 3 single measures.
 *          The second measure has a whole note tied to a whole note in the third measure.
 *          Each note has a Tremolo32nd.
 *          This test checks that all tied notes have the correct tremolo time and duration
 *          See: https://github.com/musescore/MuseScore/issues/23168
 */
TEST_F(Engraving_PlaybackEventsRendererTests, Single_Chord_Tremolo_TiedNotes)
{
    // [GIVEN] Simple piece of score (violin, 4/4, 120 bpm, Treble Cleff)
    Score* score
        = ScoreRW::readScore(PLAYBACK_EVENTS_RENDERING_DIR + "single_chord_tremolo_tied_notes/single_chord_tremolo_tied_notes.mscx");

    // [GIVEN] Fulfill articulations profile with dummy patterns
    m_defaultProfile->setPattern(ArticulationType::Tremolo32nd, m_dummyPattern);

    // [GIVEN] Dummy context
    PlaybackContextPtr ctx = std::make_shared<PlaybackContext>(score);

    // [WHEN] Render the score
    PlaybackEventsMap result;

    for (const Measure* measure = score->firstMeasure(); measure; measure = measure->nextMeasure()) {
        for (const Segment* segment = measure->first(SegmentType::ChordRest); segment; segment = segment->next(SegmentType::ChordRest)) {
            const mu::engraving::EngravingItem* element = segment->element(0);
            if (element && element->isChord()) {
                m_renderer.render(toChord(element), 0, m_defaultProfile, ctx, result);
            }
        }
    }

    // [THEN] We expect 2 lists of events (for 2 tied notes)
    EXPECT_EQ(result.size(), 2);

    constexpr timestamp_t expectedTremoloTimestamp = 2000000; // timestamp of the 1st tied note
    constexpr timestamp_t expectedTremoloDuration = WHOLE_NOTE_DURATION * 2; // total duration of all tied notes
    constexpr timestamp_t expectedTremoloTimestampTo = expectedTremoloTimestamp + expectedTremoloDuration;

    constexpr pitch_level_t expectedPitchLevel = pitchLevel(PitchClass::F, 4);
    constexpr duration_t expectedSubNoteDuration = 62500;

    size_t tremoloStartRangeEventCount = 0;
    size_t tremoloEndRangeEventCount = 0;

    for (const auto& pair : result) {
        // [THEN] Expected number of sub-notes
        EXPECT_EQ(pair.second.size(), 32);

        for (const PlaybackEvent& event : pair.second) {
            ASSERT_TRUE(std::holds_alternative<mpe::NoteEvent>(event));
            const mpe::NoteEvent& noteEvent = std::get<mpe::NoteEvent>(event);

            // [THEN] We expect that each note event has only one articulation applied
            EXPECT_EQ(noteEvent.expressionCtx().articulations.size(), 1);
            ASSERT_TRUE(noteEvent.expressionCtx().articulations.contains(ArticulationType::Tremolo32nd));

            // [THEN] Each note event has the correct articulation time and duration
            const ArticulationAppliedData& articulationData = noteEvent.expressionCtx().articulations.at(ArticulationType::Tremolo32nd);
            EXPECT_EQ(articulationData.meta.timestamp, expectedTremoloTimestamp);
            EXPECT_EQ(articulationData.meta.overallDuration, expectedTremoloDuration);

            const timestamp_t noteTimestampTo = noteEvent.arrangementCtx().actualTimestamp + noteEvent.arrangementCtx().actualDuration;

            // [THEN] Each note has the correct occupiedFrom/To
            if (noteEvent.arrangementCtx().nominalTimestamp == expectedTremoloTimestamp) {
                EXPECT_EQ(articulationData.occupiedFrom, 0);
                EXPECT_NE(articulationData.occupiedTo, HUNDRED_PERCENT);
                tremoloStartRangeEventCount++;
            } else if (noteTimestampTo == expectedTremoloTimestampTo) {
                EXPECT_NE(articulationData.occupiedFrom, 0);
                EXPECT_EQ(articulationData.occupiedTo, HUNDRED_PERCENT);
                tremoloEndRangeEventCount++;
            } else {
                EXPECT_NE(articulationData.occupiedFrom, 0);
                EXPECT_NE(articulationData.occupiedTo, HUNDRED_PERCENT);
            }

            // [THEN] Each note event has the correct pitch level
            EXPECT_EQ(noteEvent.pitchCtx().nominalPitchLevel, expectedPitchLevel);

            // [THEN] Each note event has the correct duration
            EXPECT_EQ(noteEvent.arrangementCtx().actualDuration, expectedSubNoteDuration);

            // [THEN] Each note event has the correct pitch level
            EXPECT_EQ(noteEvent.pitchCtx().nominalPitchLevel, expectedPitchLevel);

            // [THEN] Each note event has the correct duration
            EXPECT_EQ(noteEvent.arrangementCtx().actualDuration, expectedSubNoteDuration);
        }
    }

    // [THEN] We expect only 1 start & end event for the tremolo
    EXPECT_EQ(tremoloStartRangeEventCount, 1);
    EXPECT_EQ(tremoloEndRangeEventCount, 1);

    delete score;
}

/**
 * @brief PlaybackEventsRendererTests_PartiallyTiedTremolo
 */
TEST_F(Engraving_PlaybackEventsRendererTests, PartiallyTiedTremolo)
{
    // [GIVEN] Simple piece of score (violin, 4/4, 120 bpm, Treble Cleff)
    Score* score
        = ScoreRW::readScore(PLAYBACK_EVENTS_RENDERING_DIR + "partially_tied_tremolo.mscx");
    ASSERT_TRUE(score);

    // [GIVEN] Fulfill articulations profile with dummy patterns
    m_defaultProfile->setPattern(ArticulationType::Tremolo16th, m_dummyPattern);

    // [GIVEN] Dummy context
    PlaybackContextPtr ctx = std::make_shared<PlaybackContext>(score);

    // [WHEN] Render the score
    PlaybackEventsMap result;
    for (const RepeatSegment* repeat : score->repeatList()) {
        const int tickPositionOffset = repeat->utick - repeat->tick;

        for (const Measure* m : repeat->measureList()) {
            for (const Segment* s = m->first(SegmentType::ChordRest); s; s = s->next(SegmentType::ChordRest)) {
                const EngravingItem* el = s->element(0);
                if (!el || !el->isChord()) {
                    continue;
                }

                m_renderer.render(toChord(el), tickPositionOffset, m_defaultProfile, ctx, result);
            }
        }
    }

    // [THEN] We expect 4 lists of events (for each note with tremolo)
    EXPECT_EQ(result.size(), 4);

    const std::vector<timestamp_t> expectedTremoloTimestamps {
        0, // 1st measure
        5000000, // 3rd measure, outgoing partially tied A4
        5000000, // 1st measure (repeated), incoming A4
        11000000, // 3rd measure (repeated), outgoing A4 note
    };

    const std::vector<duration_t> expectedTremoloDurations {
        HALF_NOTE_DURATION, // 1st measure
        HALF_NOTE_DURATION* 2, // 3rd measure: total duration of all partially tied notes
        HALF_NOTE_DURATION* 2, // 1st measure (repeated): total duration of all partially tied notes
        HALF_NOTE_DURATION, // 3rd measure (repeated)
    };

    constexpr pitch_level_t expectedPitchLevel = pitchLevel(PitchClass::A, 4);
    constexpr size_t expectedSubNoteCount = 8;
    constexpr duration_t expectedSubNoteDuration = HALF_NOTE_DURATION / expectedSubNoteCount;

    size_t tremoloNoteNum = 0;
    size_t tremoloStartRangeEventCount = 0;
    size_t tremoloEndRangeEventCount = 0;

    for (const auto& pair : result) {
        // [THEN] Expected number of sub-notes
        EXPECT_EQ(pair.second.size(), expectedSubNoteCount);

        const timestamp_t expectedTremoloTimestamp = expectedTremoloTimestamps.at(tremoloNoteNum);
        const duration_t expectedTremoloDuration = expectedTremoloDurations.at(tremoloNoteNum);
        const timestamp_t expectedTremoloTimestampTo = expectedTremoloTimestamp + expectedTremoloDuration;

        for (const PlaybackEvent& event : pair.second) {
            ASSERT_TRUE(std::holds_alternative<mpe::NoteEvent>(event));
            const mpe::NoteEvent& noteEvent = std::get<mpe::NoteEvent>(event);

            // [THEN] We expect that each note event has only one articulation applied
            EXPECT_EQ(noteEvent.expressionCtx().articulations.size(), 1);
            ASSERT_TRUE(noteEvent.expressionCtx().articulations.contains(ArticulationType::Tremolo16th));

            // [THEN] Each note event has the correct articulation time and duration
            const ArticulationAppliedData& articulationData = noteEvent.expressionCtx().articulations.at(ArticulationType::Tremolo16th);
            EXPECT_EQ(articulationData.meta.timestamp, expectedTremoloTimestamp);
            EXPECT_EQ(articulationData.meta.overallDuration, expectedTremoloDuration);

            const timestamp_t noteTimestampTo = noteEvent.arrangementCtx().actualTimestamp + noteEvent.arrangementCtx().actualDuration;

            // [THEN] Each note has the correct occupiedFrom/To
            if (noteEvent.arrangementCtx().nominalTimestamp == expectedTremoloTimestamp) {
                EXPECT_EQ(articulationData.occupiedFrom, 0);
                EXPECT_NE(articulationData.occupiedTo, HUNDRED_PERCENT);
                tremoloStartRangeEventCount++;
            } else if (noteTimestampTo == expectedTremoloTimestampTo) {
                EXPECT_NE(articulationData.occupiedFrom, 0);
                EXPECT_EQ(articulationData.occupiedTo, HUNDRED_PERCENT);
                tremoloEndRangeEventCount++;
            } else {
                EXPECT_NE(articulationData.occupiedFrom, 0);
                EXPECT_NE(articulationData.occupiedTo, HUNDRED_PERCENT);
            }

            // [THEN] Each note event has the correct pitch level
            EXPECT_EQ(noteEvent.pitchCtx().nominalPitchLevel, expectedPitchLevel);

            // [THEN] Each note event has the correct duration
            EXPECT_EQ(noteEvent.arrangementCtx().actualDuration, expectedSubNoteDuration);
        }

        tremoloNoteNum++;
    }

    // [THEN] We expect 3 start & end events for each tremolo
    EXPECT_EQ(tremoloStartRangeEventCount, 3);
    EXPECT_EQ(tremoloEndRangeEventCount, 3);

    delete score;
}

/**
 * @brief PlaybackEventsRendererTests_Two_Chords_Tremolo
 * @details In this case we're gonna render a simple piece of score with a single measure,
 *          which starts with the F4+A4+C5 chord and ends with C5+E5+G5 chord connected by the 16-th Tremolo articulation
 */
TEST_F(Engraving_PlaybackEventsRendererTests, Two_Chords_Tremolo)
{
    // [GIVEN] Simple piece of score (piano, 4/4, 120 bpm, Treble Cleff)
    Score* score = ScoreRW::readScore(PLAYBACK_EVENTS_RENDERING_DIR + "two_chords_tremolo/two_chords_tremolo.mscx");

    Measure* firstMeasure = score->firstMeasure();
    ASSERT_TRUE(firstMeasure);

    Segment* firstSegment = firstMeasure->segments().firstCRSegment();
    ASSERT_TRUE(firstSegment);

    ChordRest* chord = firstSegment->nextChordRest(0);
    ASSERT_TRUE(chord);

    // [GIVEN] Expected disclosure
    int expectedChordsCount = 16;
    int chordNotesCount = 3;

    std::vector<duration_t> expectedDurations(expectedChordsCount, SEMI_QUAVER_NOTE_DURATION);

    std::vector<pitch_level_t> firstChordPitches = {
        pitchLevel(PitchClass::F, 4),
        pitchLevel(PitchClass::A, 4),
        pitchLevel(PitchClass::C, 5)
    };

    std::vector<pitch_level_t> secondChordPitches = {
        pitchLevel(PitchClass::C, 5),
        pitchLevel(PitchClass::E, 5),
        pitchLevel(PitchClass::G, 5)
    };

    // [GIVEN] Fulfill articulations profile with dummy patterns
    m_defaultProfile->setPattern(ArticulationType::Tremolo16th, m_dummyPattern);

    // [GIVEN] Dummy context
    PlaybackContextPtr ctx = std::make_shared<PlaybackContext>(score);

    // [WHEN] Request to render a chord
    PlaybackEventsMap result;
    m_renderer.render(chord, 0, m_defaultProfile, ctx, result);

    // [THEN] We expect that rendered note events number will match expectations
    EXPECT_EQ(result.begin()->second.size(), expectedChordsCount * chordNotesCount);

    for (int chordIdx = 0; chordIdx < expectedChordsCount; ++chordIdx) {
        for (int noteIdx = 0; noteIdx < chordNotesCount; ++noteIdx) {
            int eventIdx = (chordIdx * chordNotesCount) + noteIdx;

            const mpe::NoteEvent& noteEvent = std::get<mpe::NoteEvent>(result.begin()->second.at(eventIdx));

            // [THEN] We expect that each note event has only one articulation applied
            EXPECT_EQ(noteEvent.expressionCtx().articulations.size(), 1);
            EXPECT_TRUE(noteEvent.expressionCtx().articulations.contains(ArticulationType::Tremolo16th));

            // [THEN] We expect that each sub-note has expected duration
            EXPECT_EQ(noteEvent.arrangementCtx().nominalDuration, expectedDurations.at(chordIdx));

            // [THEN] We expect that each note event will match expected pitch disclosure
            if (chordIdx % 2 == 0) {
                EXPECT_EQ(noteEvent.pitchCtx().nominalPitchLevel, firstChordPitches.at(noteIdx));
            } else {
                EXPECT_EQ(noteEvent.pitchCtx().nominalPitchLevel, secondChordPitches.at(noteIdx));
            }
        }
    }
}
