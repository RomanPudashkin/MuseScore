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
 * @brief PlaybackEventsRendererTests_TiedNotesAndRepeats
 *  @details Checks whether we correctly calculate tied note durations when they are inside/outside repeats. See:
 *  https://github.com/musescore/MuseScore/issues/22863
 *  https://github.com/musescore/MuseScore/issues/27661
 */
TEST_F(Engraving_PlaybackEventsRendererTests, TiedNotesAndRepeats)
{
    Score* score = ScoreRW::readScore(PLAYBACK_EVENTS_RENDERING_DIR + "tied_notes_and_repeats.mscx");
    ASSERT_TRUE(score);

    // [GIVEN] Fulfill articulations profile with dummy patterns
    m_defaultProfile->setPattern(ArticulationType::Standard, m_dummyPattern);

    // [GIVEN] Dummy context
    PlaybackContextPtr ctx = std::make_shared<PlaybackContext>(score);

    // [WHEN] Render the score
    PlaybackEventsMap result;

    for (const RepeatSegment* repeatSegment : score->repeatList()) {
        const int tickPositionOffset = repeatSegment->utick - repeatSegment->tick;

        for (const Measure* m : repeatSegment->measureList()) {
            for (const Segment* s = m->first(SegmentType::ChordRest); s; s = s->next(SegmentType::ChordRest)) {
                const EngravingItem* el = s->element(0);
                if (!el || !el->isChord()) {
                    continue;
                }

                m_renderer.render(toChord(el), tickPositionOffset, m_defaultProfile, ctx, result);
            }
        }
    }

    // [THEN] Expected pitch, time and duration of each event
    const std::vector<pitch_level_t> expectedPitchList {
        // 1st measure (no notes)

        // 2nd measure
        pitchLevel(PitchClass::C, 5),
        pitchLevel(PitchClass::A, 4),

        // 2nd measure (repeated)
        pitchLevel(PitchClass::C, 5),
        pitchLevel(PitchClass::A, 4),

        // 3rd measure
        pitchLevel(PitchClass::B, 4),

        // 4th measure
        pitchLevel(PitchClass::B, 4),

        // 4th measure (repeated)
        pitchLevel(PitchClass::B, 4),
    };

    constexpr timestamp_t secondMeasureTime = WHOLE_NOTE_DURATION;
    constexpr timestamp_t secondMesaureRepeatedTime = WHOLE_NOTE_DURATION * 2;
    constexpr timestamp_t thirdMeasure = WHOLE_NOTE_DURATION * 3;
    constexpr timestamp_t fourthMeasure = WHOLE_NOTE_DURATION * 4;
    constexpr timestamp_t fourthMeasureRepeated = WHOLE_NOTE_DURATION * 5;

    const std::vector<TimestampAndDuration> expectedTnDList {
        // 1st measure (no notes)

        // 2nd measure
        { secondMeasureTime, QUARTER_NOTE_DURATION* 2 },  // 2 tied C5
        { secondMeasureTime + QUARTER_NOTE_DURATION * 2, HALF_NOTE_DURATION }, // A4 tied to a quarter A4 outside of the repeat

        // 2nd measure (repeated)
        { secondMesaureRepeatedTime, QUARTER_NOTE_DURATION* 2 },  // 2 tied C5
        { secondMesaureRepeatedTime + HALF_NOTE_DURATION, HALF_NOTE_DURATION + QUARTER_NOTE_DURATION }, // A4 tied to a quarter A4 outside of the repeat

        // 3rd measure
        { thirdMeasure + QUARTER_NOTE_DURATION * 3, QUARTER_NOTE_DURATION* 2 }, // B4 tied to a quarter B4 in the next measure

        // 4th measure
        { fourthMeasure + QUARTER_NOTE_DURATION * 3, QUARTER_NOTE_DURATION* 2 }, // B4 tied to a quarter B4 in the next repeat segment

        // 4th measure (repeated)
        { fourthMeasureRepeated + QUARTER_NOTE_DURATION * 3, QUARTER_NOTE_DURATION + HALF_NOTE_DURATION }, // B4 tied to a half B4 in the next measure
    };

    ASSERT_EQ(expectedPitchList.size(), expectedTnDList.size());
    EXPECT_FALSE(result.empty());

    int eventNum = 0;
    for (const auto& pair : result) {
        for (const mpe::PlaybackEvent& event : pair.second) {
            ASSERT_TRUE(std::holds_alternative<mpe::NoteEvent>(event));

            const TimestampAndDuration& expectedTnD = expectedTnDList.at(eventNum);
            const mpe::NoteEvent& noteEvent = std::get<mpe::NoteEvent>(event);

            EXPECT_EQ(pair.first, expectedTnD.timestamp);
            EXPECT_EQ(noteEvent.arrangementCtx().actualTimestamp, expectedTnD.timestamp);
            EXPECT_EQ(noteEvent.arrangementCtx().actualDuration, expectedTnD.duration);
            EXPECT_EQ(noteEvent.pitchCtx().nominalPitchLevel, expectedPitchList.at(eventNum));

            ++eventNum;
        }
    }

    EXPECT_EQ(eventNum, expectedTnDList.size());

    delete score;
}

/**
 * @brief PlaybackEventsRendererTests_PartialTie
 * @details Checks whether we correctly calculate the duration of partially tied notes
 */
TEST_F(Engraving_PlaybackEventsRendererTests, PartialTie)
{
    Score* score = ScoreRW::readScore(PLAYBACK_EVENTS_RENDERING_DIR + "partial_tie.mscx");

    // [GIVEN] Fulfill articulations profile with dummy patterns
    m_defaultProfile->setPattern(ArticulationType::Standard, m_dummyPattern);

    // [GIVEN] Dummy context
    PlaybackContextPtr ctx = std::make_shared<PlaybackContext>(score);

    // [WHEN] Render the score
    PlaybackEventsMap result;

    for (const RepeatSegment* repeatSegment : score->repeatList()) {
        int tickPositionOffset = repeatSegment->utick - repeatSegment->tick;

        for (const Measure* m : repeatSegment->measureList()) {
            for (const Segment* s = m->first(SegmentType::ChordRest); s; s = s->next(SegmentType::ChordRest)) {
                const EngravingItem* el = s->element(0);
                if (!el || !el->isChord()) {
                    continue;
                }

                m_renderer.render(toChord(el), tickPositionOffset, m_defaultProfile, ctx, result);
            }
        }
    }

    // [THEN] Expected pitch, time and duration of each event
    std::vector<pitch_level_t> expectedPitchList {
        // 1st measure
        pitchLevel(PitchClass::A, 4),

        // 2nd measure: no notes

        // 3rd measure
        pitchLevel(PitchClass::F, 4),
        pitchLevel(PitchClass::F, 4),
        pitchLevel(PitchClass::F, 4),
        pitchLevel(PitchClass::A, 4), // partial tie to a whole note, also tied to a quarter note in the 4th measure

        // 1st measure (repeated)
        // 2nd measure (repeated)

        // 3rd measure (repeated)
        pitchLevel(PitchClass::F, 4),
        pitchLevel(PitchClass::F, 4),
        pitchLevel(PitchClass::F, 4),
        pitchLevel(PitchClass::A, 4),

        // 4th measure (2nd repeat segment): 1 tied quarter A4 note, skip
    };

    timestamp_t thirdMeasureTime = WHOLE_NOTE_DURATION * 2;
    timestamp_t thirdMeasureRepeatedTime = WHOLE_NOTE_DURATION * 3 + WHOLE_NOTE_DURATION * 2;

    std::vector<TimestampAndDuration> expectedTnDList {
        // 1st measure
        { 0, WHOLE_NOTE_DURATION },

        // 2nd measure: no notes

        // 3rd measure
        { thirdMeasureTime, QUARTER_NOTE_DURATION },
        { thirdMeasureTime + QUARTER_NOTE_DURATION, QUARTER_NOTE_DURATION },
        { thirdMeasureTime + QUARTER_NOTE_DURATION * 2, QUARTER_NOTE_DURATION },
        { thirdMeasureTime + QUARTER_NOTE_DURATION * 3, QUARTER_NOTE_DURATION + WHOLE_NOTE_DURATION }, // partial tie to a whole A4 note

        // 1st measure (repeated): skip the whole A4 note
        // 2nd measure (repeated): no notes

        // 3rd measure (repeated)
        { thirdMeasureRepeatedTime,  QUARTER_NOTE_DURATION },
        { thirdMeasureRepeatedTime + QUARTER_NOTE_DURATION, QUARTER_NOTE_DURATION },
        { thirdMeasureRepeatedTime + QUARTER_NOTE_DURATION * 2, QUARTER_NOTE_DURATION },
        { thirdMeasureRepeatedTime + QUARTER_NOTE_DURATION * 3, QUARTER_NOTE_DURATION* 2 }, // also tied to a quarter note in the 4th measure

        // 4th measure (2nd repeat segment): 1 tied quarter A4 note, skip
    };

    ASSERT_EQ(expectedPitchList.size(), expectedTnDList.size());
    EXPECT_FALSE(result.empty());

    int eventNum = 0;
    for (const auto& pair : result) {
        for (const mpe::PlaybackEvent& event : pair.second) {
            ASSERT_TRUE(std::holds_alternative<mpe::NoteEvent>(event));

            const TimestampAndDuration& expectedTnD = expectedTnDList.at(eventNum);
            const mpe::NoteEvent& noteEvent = std::get<mpe::NoteEvent>(event);

            EXPECT_EQ(pair.first, expectedTnD.timestamp);
            EXPECT_EQ(noteEvent.arrangementCtx().actualTimestamp, expectedTnD.timestamp);
            EXPECT_EQ(noteEvent.arrangementCtx().actualDuration, expectedTnD.duration);
            EXPECT_EQ(noteEvent.pitchCtx().nominalPitchLevel, expectedPitchList.at(eventNum));

            ++eventNum;
        }
    }

    EXPECT_EQ(eventNum, expectedTnDList.size());

    delete score;
}

/**
 * @brief PlaybackEventsRendererTests_TrillLine_TiedNotes
 * Checks that we can render the trill line if it doesn't last the full duration of the tied notes
 * See: https://github.com/musescore/MuseScore/issues/18676
 */
TEST_F(Engraving_PlaybackEventsRendererTests, TrillLine_TiedNotes)
{
    // [GIVEN] Simple piece of score (violin, 4/4, 120 bpm, Treble Cleff)
    Score* score
        = ScoreRW::readScore(PLAYBACK_EVENTS_RENDERING_DIR + "trill_line_on_tied_notes.mscx");

    // [GIVEN] Fulfill articulations profile with dummy patterns
    m_defaultProfile->setPattern(ArticulationType::Standard, m_dummyPattern);
    m_defaultProfile->setPattern(ArticulationType::Trill, m_dummyPattern);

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

    // [THEN] We expect 4 lists of events (for 4 tied notes)
    EXPECT_EQ(result.size(), 4);

    constexpr timestamp_t expectedTrillTimestamp = WHOLE_NOTE_DURATION; // timestamp of the 2nd tied note (where the trill starts)
    constexpr duration_t expectedTrillDuration = WHOLE_NOTE_DURATION * 2;
    constexpr timestamp_t expectedTrillTimestampTo = expectedTrillTimestamp + expectedTrillDuration;

    size_t noteNum = 0;
    size_t trillStartRangeEventCount = 0;
    size_t trillEndRangeEventCount = 0;

    for (const auto& pair : result) {
        for (const PlaybackEvent& event : pair.second) {
            ASSERT_TRUE(std::holds_alternative<mpe::NoteEvent>(event));
            const mpe::NoteEvent& noteEvent = std::get<mpe::NoteEvent>(event);

            // [THEN] We expect that each note event has only one articulation applied
            ASSERT_EQ(noteEvent.expressionCtx().articulations.size(), 1);

            if (noteNum == 0 || noteNum == 3) {
                // [THEN] Normal notes (no trill)
                EXPECT_EQ(pair.second.size(), 1);
                EXPECT_TRUE(noteEvent.expressionCtx().articulations.contains(ArticulationType::Standard));
                EXPECT_EQ(noteEvent.pitchCtx().nominalPitchLevel, pitchLevel(PitchClass::A, 4));

                // [THEN] Each note event has the correct duration
                EXPECT_EQ(noteEvent.arrangementCtx().actualDuration, WHOLE_NOTE_DURATION);
            } else {
                // [THEN] Notes under the trill line
                constexpr size_t expectedSubNotes = 32;
                EXPECT_EQ(pair.second.size(), expectedSubNotes);

                // [THEN] Each note event has the correct articulation time and duration
                const ArticulationAppliedData& articulationData = noteEvent.expressionCtx().articulations.at(ArticulationType::Trill);
                EXPECT_EQ(articulationData.meta.timestamp, expectedTrillTimestamp);
                EXPECT_EQ(articulationData.meta.overallDuration, expectedTrillDuration);

                const timestamp_t noteTimestampTo = noteEvent.arrangementCtx().actualTimestamp + noteEvent.arrangementCtx().actualDuration;

                // [THEN] Each note has the correct occupiedFrom/To
                if (noteEvent.arrangementCtx().nominalTimestamp == expectedTrillTimestamp) {
                    EXPECT_EQ(articulationData.occupiedFrom, 0);
                    EXPECT_NE(articulationData.occupiedTo, HUNDRED_PERCENT);
                    trillStartRangeEventCount++;
                } else if (noteTimestampTo == expectedTrillTimestampTo) {
                    EXPECT_NE(articulationData.occupiedFrom, 0);
                    EXPECT_EQ(articulationData.occupiedTo, HUNDRED_PERCENT);
                    trillEndRangeEventCount++;
                } else {
                    EXPECT_NE(articulationData.occupiedFrom, 0);
                    EXPECT_NE(articulationData.occupiedTo, HUNDRED_PERCENT);
                }

                // [THEN] Each note event has the correct duration
                constexpr duration_t expectedSubNoteDuration = WHOLE_NOTE_DURATION / expectedSubNotes;
                EXPECT_EQ(noteEvent.arrangementCtx().actualDuration, expectedSubNoteDuration);
            }
        }

        ++noteNum;
    }

    // [THEN] We expect only 1 start & end event for the trill
    EXPECT_EQ(trillStartRangeEventCount, 1);
    EXPECT_EQ(trillEndRangeEventCount, 1);

    delete score;
}

/**
 * @brief PlaybackEventsRendererTests_Trill_TiedNotes
 * Checks that we can render the normal trill (ornament) if it starts from a tied note
 * See: https://github.com/musescore/MuseScore/issues/18676
 * See: https://github.com/musescore/MuseScore/issues/27472
 */
TEST_F(Engraving_PlaybackEventsRendererTests, Trill_TiedNotes)
{
    // [GIVEN] Simple piece of score (violin, 4/4, 120 bpm, Treble Cleff)
    Score* score
        = ScoreRW::readScore(PLAYBACK_EVENTS_RENDERING_DIR + "trill_on_tied_notes.mscx");

    ASSERT_TRUE(score);
    ASSERT_EQ(score->repeatList().size(), 2);

    // [GIVEN] Fulfill articulations profile with dummy patterns
    m_defaultProfile->setPattern(ArticulationType::Trill, m_dummyPattern);

    // [GIVEN] Dummy context
    PlaybackContextPtr ctx = std::make_shared<PlaybackContext>(score);

    // [GIVEN] The chord we want to render
    const Measure* firstMeasure = score->firstMeasure();
    ASSERT_TRUE(firstMeasure);

    const Segment* firstSegment = firstMeasure->segments().firstCRSegment();
    ASSERT_TRUE(firstSegment);

    const ChordRest* cr = firstSegment->nextChordRest(0);
    ASSERT_TRUE(cr);
    ASSERT_TRUE(cr->isChord());

    const Chord* chord = toChord(cr);
    ASSERT_EQ(chord->notes().size(), 1);
    ASSERT_EQ(chord->articulations().size(), 1);

    const Articulation* articulation = chord->articulations().front();
    ASSERT_TRUE(articulation->isOrnament());
    ASSERT_EQ(toOrnament(articulation)->symId(), SymId::ornamentTrill);

    // [WHEN] Render the chord
    PlaybackEventsMap result;
    for (const RepeatSegment* repeatSegment : score->repeatList()) {
        int tickPositionOffset = repeatSegment->utick - repeatSegment->tick;
        m_renderer.render(toChord(chord), tickPositionOffset, m_defaultProfile, ctx, result);
    }

    // [THEN] We expect 2 lists of events (for each repeat segment)
    EXPECT_EQ(result.size(), score->repeatList().size());

    constexpr duration_t expectedTrillDuration = WHOLE_NOTE_DURATION * 2; // 2 tied notes
    const std::vector<timestamp_t> expectedTrillTimestamps {
        0,
        expectedTrillDuration, // 2nd repeat segment
    };

    size_t repeatSegmentNum = 0;
    size_t trillStartRangeEventCount = 0;
    size_t trillEndRangeEventCount = 0;

    for (const auto& pair : result) {
        // [THEN] Sub-notes of the trill
        constexpr size_t expectedSubNotes = 64;
        EXPECT_EQ(pair.second.size(), expectedSubNotes);

        const timestamp_t expectedTrillTimestamp = expectedTrillTimestamps.at(repeatSegmentNum);
        const timestamp_t expectedTrillTimestampTo = expectedTrillTimestamp + expectedTrillDuration;
        ++repeatSegmentNum;

        for (const PlaybackEvent& event : pair.second) {
            ASSERT_TRUE(std::holds_alternative<mpe::NoteEvent>(event));
            const mpe::NoteEvent& noteEvent = std::get<mpe::NoteEvent>(event);

            // [THEN] We expect that each note event has only one articulation applied
            ASSERT_EQ(noteEvent.expressionCtx().articulations.size(), 1);

            // [THEN] Each note event has the correct articulation time and duration
            const ArticulationAppliedData& articulationData = noteEvent.expressionCtx().articulations.at(ArticulationType::Trill);
            EXPECT_EQ(articulationData.meta.timestamp, expectedTrillTimestamp);
            EXPECT_EQ(articulationData.meta.overallDuration, expectedTrillDuration);

            const timestamp_t noteTimestampTo = noteEvent.arrangementCtx().actualTimestamp + noteEvent.arrangementCtx().actualDuration;

            // [THEN] Each note has the correct occupiedFrom/To
            if (noteEvent.arrangementCtx().nominalTimestamp == expectedTrillTimestamp) {
                EXPECT_EQ(articulationData.occupiedFrom, 0);
                EXPECT_NE(articulationData.occupiedTo, HUNDRED_PERCENT);
                trillStartRangeEventCount++;
            } else if (noteTimestampTo == expectedTrillTimestampTo) {
                EXPECT_NE(articulationData.occupiedFrom, 0);
                EXPECT_EQ(articulationData.occupiedTo, HUNDRED_PERCENT);
                trillEndRangeEventCount++;
            } else {
                EXPECT_NE(articulationData.occupiedFrom, 0);
                EXPECT_NE(articulationData.occupiedTo, HUNDRED_PERCENT);
            }

            // [THEN] Each note event has the correct duration
            constexpr duration_t expectedSubNoteDuration = expectedTrillDuration / expectedSubNotes;
            EXPECT_EQ(noteEvent.arrangementCtx().actualDuration, expectedSubNoteDuration);
        }
    }

    // [THEN] We expect 2 start & end event for each trill
    EXPECT_EQ(trillStartRangeEventCount, 2);
    EXPECT_EQ(trillEndRangeEventCount, 2);

    delete score;
}
