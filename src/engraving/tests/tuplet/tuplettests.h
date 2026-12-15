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

#include <gtest/gtest.h>

#include "engraving/dom/beam.h"
#include "engraving/dom/chord.h"
#include "engraving/dom/drumset.h"
#include "engraving/dom/excerpt.h"
#include "engraving/dom/input.h"
#include "engraving/dom/factory.h"
#include "engraving/dom/masterscore.h"
#include "engraving/dom/measure.h"
#include "engraving/dom/note.h"
#include "engraving/dom/part.h"
#include "engraving/dom/segment.h"
#include "engraving/dom/staff.h"
#include "engraving/dom/stafftype.h"
#include "engraving/dom/stringdata.h"
#include "engraving/dom/timesig.h"
#include "engraving/dom/tuplet.h"
#include "engraving/editing/editbeam.h"
#include "engraving/editing/editcrossstaff.h"
#include "engraving/editing/editerror.h"
#include "engraving/editing/editmeasurerepeat.h"
#include "engraving/editing/edittie.h"
#include "engraving/editing/edittimesig.h"
#include "engraving/editing/edittuplet.h"
#include "engraving/editing/noteinput.h"
#include "engraving/editing/splitjoinmeasure.h"
#include "engraving/editing/transaction/transaction.h"

#include "utils/scorerw.h"
#include "utils/scorecomp.h"
#include "utils/testutils.h"

namespace mu::engraving {
static const muse::io::path_t TUPLET_DATA_DIR("tuplet_data/");

class Engraving_TupletTests : public ::testing::Test
{
public:
    struct LongNoteEntry {
        int bar;
        int chordRest;
        Fraction duration;
        std::string rhythm;
        bool rest = false;
    };

    bool createTuplet(int n, ChordRest* cr);
    void tuplet(const char* p1, const char* p2);
    void split(const char* p1, const char* p2);
    void enterLongNotes(const muse::io::path_t& file, const std::vector<LongNoteEntry>& entries);
    void enterQuarters(MasterScore* score, track_idx_t track);
    void addQuarterTriplet(MasterScore* score, track_idx_t track);
    void insertQuarter(Score* score, track_idx_t track, const Fraction& tick, muse::Ret& ret);

    static std::string rhythm(Measure* measure, track_idx_t track = 0);
    static ChordRest* chordRestAt(Measure* measure, size_t index);
    static Measure* measureAt(Score* score, int index);
    static bool addTuplet(ChordRest* cr, const Fraction& ratio, const TDuration& baseLen);
    static std::vector<Tuplet*> addTuplets(Score* score, const Fraction& ratio);
    static void addSecondStaff(Score* score, bool linked);
    static std::vector<Tuplet*> addTupletsWithSelectedDurations(Score* score, const Fraction& ratio);
    static Tuplet* addNestedTriplets(Measure* measure, const std::vector<int>& pitches);
    static void changeProperty(EngravingItem* item, Pid pid, const PropertyValue& value);
    static void moveToStaffBelow(Measure* measure, size_t from, size_t to);
    static void addEighthJoinedToBeam(Measure* measure, size_t index, int pitch);
    static Measure* measureWithQuarters(MasterScore* score);
    static MasterScore* pendingTupletScore(NoteEntryMethod method = NoteEntryMethod::BY_DURATION);
    static void setPendingTriplet(Score* score, bool durationAsSubdivision);
    static muse::Ret pressDuration(Score* score, DurationType duration);
    static muse::Ret clickNote(Score* score, const Fraction& tick, int line, bool beyondScore = false);
    static void setPendingTuplet(Score* score, const Fraction& ratio, bool durationAsSubdivision);
    static void enterVoice2Quarters(Score* score);
    static void enterNote(Score* score, int pitch = 60, bool addToChord = false);
    static muse::Ret playMidiNote(Score* score, int pitch);
    static void repeatChord(Score* score, const Chord* chord);
    static MasterScore* tripletAfterQuarterScore(NoteEntryMethod method, DurationType duration,
                                                 const std::vector<NoteVal>& notes = { NoteVal(60) });
    static MasterScore* tripletBeyondScoreScore(DurationType duration);
    static MasterScore* drumTripletScore();
    static int unmappedDrumPitch(const Score* score);
    static MasterScore* pendingTupletTabScore();
    static void addFret(Score* score, int fret);
    static void pressDot(Score* score, int dots);
    static muse::Ret enterLetter(Score* score, int note = 0, bool addToChord = false);
    static muse::Ret enterRest(Score* score);
    static void enterDrum(Score* score, int drumPitch);
    static bool waitForTuplet(Score* score, bool durationAsSubdivision, const Fraction& ratio = Fraction(3, 2));
    static MasterScore* noteNameTupletScore(const TDuration& duration, bool durationAsSubdivision = true);
    static MasterScore* noteNameBeat4Score();
    static MasterScore* drumScore();
    static MasterScore* nestedPendingTupletScore(const TDuration& outer = TDuration(DurationType::V_QUARTER),
                                                 const TDuration& inner = TDuration(DurationType::V_EIGHTH));
};
}
