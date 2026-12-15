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

#include "tuplettests.h"

namespace mu::engraving {
bool Engraving_TupletTests::createTuplet(int n, ChordRest* cr)
{
    if (cr->durationType() < TDuration(DurationType::V_128TH)) {
        return false;
    }

    Fraction f(cr->ticks());
    Fraction tick = cr->tick();
    Tuplet* ot    = cr->tuplet();

    f.reduce();         //measure duration might not be reduced
    Fraction ratio(n, f.numerator());
    Fraction fr(1, f.denominator());
    while (ratio.numerator() >= ratio.denominator() * 2) {
        ratio *= Fraction(1, 2);
        fr    *= Fraction(1, 2);
    }

    Tuplet* tuplet = Factory::createTuplet(cr->score()->dummy());
    tuplet->setRatio(ratio);

    //
    // "fr" is the fraction value of one tuple element
    //
    // "tuplet time" is "normal time" / tuplet->ratio()
    //    Example: an 1/8 has 240 midi ticks, in an 1/8 triplet the note
    //             has a tick duration of 240 / (3/2) = 160 ticks
    //             (assume tpq = 480)
    //

    tuplet->setTicks(f);
    TDuration baseLen(fr);
    tuplet->setBaseLen(baseLen);

    tuplet->setTrack(cr->track());
    tuplet->setTick(tick);
    Measure* measure = cr->measure();
    tuplet->setOwnershipParent(measure);

    if (ot) {
        tuplet->setTuplet(ot);
    }
    cr->score()->startCmd(TranslatableString::untranslatable("Engraving tuplet tests"));
    cr->score()->cmdCreateTuplet(cr, tuplet);
    cr->score()->endCmd();
    return true;
}

// four quarters C D E F from the start of the first bar
void Engraving_TupletTests::enterQuarters(MasterScore* score, track_idx_t track)
{
    InputState& is = score->inputState();
    is.setTrack(track);
    is.setSegment(score->tick2segment(Fraction(0, 1), false, SegmentType::ChordRest));
    is.setDuration(DurationType::V_QUARTER);
    is.setNoteEntryMode(true);
    is.setNoteEntryMethod(NoteEntryMethod::BY_DURATION);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
        for (int pitch : { 60, 62, 64, 65 }) {
            NoteVal nval(pitch);
            NoteInput::addPitch(tx, score, nval, false);
        }
    });
}

// a quarter triplet on beats 1-2 of the first bar: beat 2 falls inside its second note
void Engraving_TupletTests::addQuarterTriplet(MasterScore* score, track_idx_t track)
{
    InputState& is = score->inputState();
    is.setTrack(track);
    is.setSegment(score->tick2segment(Fraction(0, 1), false, SegmentType::ChordRest));
    is.setDuration(DurationType::V_HALF);
    is.setNoteEntryMode(true);
    is.setNoteEntryMethod(NoteEntryMethod::BY_DURATION);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
        NoteVal nval(55);
        Note* note = NoteInput::addPitch(tx, score, nval, false);
        score->addTuplet(tx, note->chord(), Fraction(3, 2), TupletNumberType::SHOW_NUMBER, TupletBracketType::AUTO_BRACKET);
    });
    const Segment* start = score->firstMeasure()->findSegment(SegmentType::ChordRest, Fraction(0, 1));
    const ChordRest* first = start ? toChordRest(start->element(track)) : nullptr;
    ASSERT_TRUE(first);
    ASSERT_TRUE(first->tuplet());
    ASSERT_EQ(first->tuplet()->ticks(), Fraction(1, 2));
}

// Insert mode: a quarter C before the note at tick
void Engraving_TupletTests::insertQuarter(Score* score, track_idx_t track, const Fraction& tick, muse::Ret& ret)
{
    InputState& is = score->inputState();
    is.setNoteEntryMode(true);
    is.setNoteEntryMethod(NoteEntryMethod::TIMEWISE);
    is.setTrack(track);
    is.setSegment(score->tick2segment(tick, false, SegmentType::ChordRest));
    ASSERT_TRUE(is.cr());
    ASSERT_TRUE(is.cr()->isChord());
    score->select(toChord(is.cr())->upNote());
    is.setTrack(track);
    is.setDuration(DurationType::V_QUARTER);
    ret = score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
        NoteInput::addPitch(tx, score, NoteInputParams { 0 }, false, false);
    });
}

void Engraving_TupletTests::tuplet(const char* p1, const char* p2)
{
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + p1);
    Measure* m1 = score->firstMeasure();
    ASSERT_TRUE(m1);
    Measure* m2 = m1->nextMeasure();
    ASSERT_TRUE(m2);

    EXPECT_TRUE(m1 != m2);

    Segment* s = m2->first(SegmentType::ChordRest);
    ASSERT_TRUE(s);
    Chord* c = toChord(s->element(0));
    ASSERT_TRUE(c);

    EXPECT_TRUE(createTuplet(3, c));

    EXPECT_TRUE(ScoreComp::saveCompareScore(score, p1, TUPLET_DATA_DIR + p2));
    delete score;
}

void Engraving_TupletTests::split(const char* p1, const char* p2)
{
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + p1);
    Measure* m         = score->firstMeasure();
    TimeSig* ts        = Factory::createTimeSig(score->dummy());
    ts->setSig(Fraction(3, 4), TimeSigType::NORMAL);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Engraving tuplet tests"), [&](Transaction& tx) {
        EditData dd(0);
        dd.dropElement = ts;
        dd.modifiers = {};
        dd.dragOffset = QPointF();
        dd.track = 0;
        m->drop(tx, dd);
    });

    EXPECT_TRUE(ScoreComp::saveCompareScore(score, p1, TUPLET_DATA_DIR + p2));
    delete score;
}

// the rhythm of a track in a measure, e.g. "3:5[8~ 8 r8] 8. 4": durations as note values
// (r = rest, . = dot, ~ = tie, R = measure rest), tuplets as actual:normal[...]
std::string Engraving_TupletTests::rhythm(Measure* measure, track_idx_t track)
{
    std::string result;
    std::vector<const Tuplet*> open;
    for (Segment* s = measure->first(SegmentType::ChordRest); s; s = s->next(SegmentType::ChordRest)) {
        const ChordRest* cr = toChordRest(s->element(track));
        if (!cr) {
            continue;
        }

        std::vector<const Tuplet*> tuplets;
        for (const Tuplet* t = cr->tuplet(); t; t = t->tuplet()) {
            tuplets.insert(tuplets.begin(), t);
        }
        size_t common = 0;
        while (common < open.size() && common < tuplets.size() && open[common] == tuplets[common]) {
            ++common;
        }
        for (; open.size() > common; open.pop_back()) {
            result += "]";
        }
        for (size_t i = common; i < tuplets.size(); ++i) {
            result += " " + std::to_string(tuplets[i]->ratio().numerator()) + ":"
                      + std::to_string(tuplets[i]->ratio().denominator()) + "[";
            open.push_back(tuplets[i]);
        }

        result += (result.empty() || result.back() == '[') ? "" : " ";
        if (cr->durationType().type() == DurationType::V_MEASURE) {
            result += "R";
            continue;
        }
        result += cr->isRest() ? "r" : "";
        result += std::to_string(1 << (static_cast<int>(cr->durationType().type()) - static_cast<int>(DurationType::V_WHOLE)));
        result += std::string(cr->durationType().dots(), '.');
        result += cr->isChord() && toChord(cr)->upNote()->tieFor() ? "~" : "";
    }
    result += std::string(open.size(), ']');
    const size_t start = result.find_first_not_of(' ');
    return start == std::string::npos ? std::string() : result.substr(start);
}

void Engraving_TupletTests::enterLongNotes(const muse::io::path_t& file, const std::vector<LongNoteEntry>& entries)
{
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + file + ".mscx");
    ASSERT_TRUE(score);

    for (const LongNoteEntry& e : entries) {
        Measure* m = score->firstMeasure();
        for (int i = 0; i < e.bar; ++i) {
            m = m->nextMeasure();
        }
        Segment* s = m->first(SegmentType::ChordRest);
        for (int i = 0; i < e.chordRest; ++i) {
            s = s->next(SegmentType::ChordRest);
        }
        ASSERT_TRUE(toChordRest(s->element(0))->tuplet());

        score->startCmd(TranslatableString::untranslatable("Engraving tuplet tests"));
        score->setNoteRest(s, 0, e.rest ? NoteVal() : NoteVal(72), e.duration, DirectionV::AUTO);
        score->endCmd();
        EXPECT_EQ(rhythm(m), e.rhythm) << "bar " << e.bar + 1;
    }

    EXPECT_TRUE(score->sanityCheck());
    delete score;
}

ChordRest* Engraving_TupletTests::chordRestAt(Measure* measure, size_t index)
{
    size_t i = 0;
    for (Segment* s = measure->first(SegmentType::ChordRest); s; s = s->next(SegmentType::ChordRest)) {
        if (i++ == index) {
            return toChordRest(s->element(0));
        }
    }
    return nullptr;
}

Measure* Engraving_TupletTests::measureAt(Score* score, int index)
{
    Measure* m = score->firstMeasure();
    for (int i = 0; m && i < index; ++i) {
        m = m->nextMeasure();
    }
    return m;
}

bool Engraving_TupletTests::addTuplet(ChordRest* cr, const Fraction& ratio, const TDuration& baseLen)
{
    Tuplet* tuplet = nullptr;

    Score* score = cr->score();
    score->transactionManager()->transaction(TranslatableString::untranslatable("Add tuplet"), [&](Transaction& tx) {
        tuplet = score->addTuplet(tx, cr, ratio, baseLen, TupletNumberType::SHOW_NUMBER, TupletBracketType::AUTO_BRACKET);
    });

    return tuplet;
}

// Divides the selected chords/rests, as the tuplet commands do
std::vector<Tuplet*> Engraving_TupletTests::addTuplets(Score* score, const Fraction& ratio)
{
    std::vector<Tuplet*> tuplets;
    score->transactionManager()->transaction(TranslatableString::untranslatable("Engraving tuplet tests"), [&](Transaction& tx) {
        tuplets = EditTuplet::addTuplets(tx, score, ratio, TupletNumberType::SHOW_NUMBER, TupletBracketType::AUTO_BRACKET,
                                         /*autoBaseLen*/ true);
    });
    return tuplets;
}

// Adds a second staff to the first staff's part, linked to it or with measure rests
void Engraving_TupletTests::addSecondStaff(Score* score, bool linked)
{
    score->startCmd(TranslatableString::untranslatable("Engraving tuplet tests"));
    Staff* staff = score->staff(0);
    Staff* newStaff = Factory::createStaff(staff->part());
    newStaff->setPart(staff->part());
    score->undoInsertStaff(newStaff, 1, /*createRests*/ !linked);
    if (linked) {
        Excerpt::cloneStaff(staff, newStaff);
    }
    score->endCmd();
}

// Checks and adds tuplets that use the selected durations as the subdivision, as the tuplet commands do
std::vector<Tuplet*> Engraving_TupletTests::addTupletsWithSelectedDurations(Score* score, const Fraction& ratio)
{
    if (!EditTuplet::checkAddTupletsWithSelectedDurations(score, ratio)) {
        return {};
    }

    std::vector<Tuplet*> tuplets;
    const muse::Ret ret
        = score->transactionManager()->transaction(TranslatableString::untranslatable("Engraving tuplet tests"), [&](Transaction& tx) {
        tuplets = EditTuplet::addTuplets(tx, score, ratio, TupletNumberType::SHOW_NUMBER, TupletBracketType::AUTO_BRACKET,
                                         /*autoBaseLen*/ true, TupletSelectedDuration::SUBDIVISION);
    });
    EXPECT_TRUE(ret);
    return tuplets;
}

//-----------------------------------------
//    addNestedTriplets
//     fills a half note's length at the start of a bar with a quarter triplet
//     of three eighth triplets, the given pitches in each,
//     and returns the outer triplet
//-----------------------------------------

Tuplet* Engraving_TupletTests::addNestedTriplets(Measure* measure, const std::vector<int>& pitches)
{
    Score* score = measure->score();
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction&) {
        score->setNoteRest(measure->first(SegmentType::ChordRest), 0, NoteVal(pitches[0]), Fraction(1, 2));
    });
    if (!addTuplet(chordRestAt(measure, 0), Fraction(3, 2), DurationType::V_QUARTER)) {
        ADD_FAILURE() << "quarter triplet not added";
        return nullptr;
    }
    for (size_t i = 0; i < 9; i += 3) {
        if (!addTuplet(chordRestAt(measure, i), Fraction(3, 2), DurationType::V_EIGHTH)) {
            ADD_FAILURE() << "eighth triplet not added at element " << i;
            return nullptr;
        }
    }
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction&) {
        for (size_t i = 0; i < 9; ++i) {
            score->setNoteRest(chordRestAt(measure, i)->segment(), 0, NoteVal(pitches[i % 3]), Fraction(1, 8));
        }
    });
    const std::string expected = "3:2[ 3:2[8 8 8] 3:2[8 8 8] 3:2[8 8 8]]";
    const std::string result = rhythm(measure);
    if (result.substr(0, expected.size()) != expected) {
        ADD_FAILURE() << "unexpected rhythm: " << result;
        return nullptr;
    }
    return chordRestAt(measure, 0)->tuplet()->tuplet();
}

void Engraving_TupletTests::changeProperty(EngravingItem* item, Pid pid, const PropertyValue& value)
{
    item->score()->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction&) {
        item->undoChangeProperty(pid, value);
    });
}

// moves to the staff below the chords from index `from` up to, but not including, index `to`
void Engraving_TupletTests::moveToStaffBelow(Measure* measure, size_t from, size_t to)
{
    Score* score = measure->score();
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
        for (size_t i = from; i < to; ++i) {
            EditCrossStaff::moveDown(tx, score, chordRestAt(measure, i));
        }
    });
}

// writes an eighth note over the rest at `index` and joins its beam to the previous chord's
void Engraving_TupletTests::addEighthJoinedToBeam(Measure* measure, size_t index, int pitch)
{
    Score* score = measure->score();
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction&) {
        score->setNoteRest(chordRestAt(measure, index)->segment(), 0, NoteVal(pitch), Fraction(1, 8));
    });
    score->select(chordRestAt(measure, index), SelectType::SINGLE);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
        EditBeam::setBeamMode(tx, score, BeamMode::MID);
    });
}

//! A measure of four quarters
Measure* Engraving_TupletTests::measureWithQuarters(MasterScore* score)
{
    InputState& is = score->inputState();
    is.setTrack(0);
    is.setSegment(score->tick2segment(Fraction(0, 1), false, SegmentType::ChordRest));
    is.setNoteEntryMode(true);
    is.setNoteEntryMethod(NoteEntryMethod::BY_DURATION);
    is.setDuration(DurationType::V_QUARTER);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
        for (int i = 0; i < 4; ++i) {
            NoteVal nval(60);
            NoteInput::addPitch(tx, score, nval, false);
        }
    });
    return score->firstMeasure();
}

MasterScore* Engraving_TupletTests::pendingTupletScore(NoteEntryMethod method)
{
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + "empty.mscx");
    if (!score) {
        return nullptr;
    }
    InputState& is = score->inputState();
    is.setTrack(0);
    is.setSegment(score->tick2segment(Fraction(0, 1), false, SegmentType::ChordRest));
    is.setDuration(DurationType::V_QUARTER);
    is.setNotes({ NoteVal(60) });
    is.setNoteEntryMode(true);
    is.setNoteEntryMethod(method);
    return score;
}

// like a triplet command in By duration or Rhythm input
void Engraving_TupletTests::setPendingTriplet(Score* score, bool durationAsSubdivision)
{
    InputState& is = score->inputState();
    PendingTuplet pending;
    pending.ratio = Fraction(3, 2);
    pending.numberType = TupletNumberType::SHOW_NUMBER;
    pending.bracketType = TupletBracketType::AUTO_BRACKET;
    pending.autoBaseLen = true;
    pending.durationAsSubdivision = durationAsSubdivision;
    pending.tick = is.tick();
    pending.track = is.track();
    pending.beyondScore = is.beyondScore();
    is.setPendingTuplet(pending);
}

muse::Ret Engraving_TupletTests::pressDuration(Score* score, DurationType duration)
{
    return score->transactionManager()->transaction(TranslatableString::untranslatable("Pending tuplet tests"), [&](Transaction& tx) {
        NoteInput::setDuration(tx, score, duration);
    });
}

// a click on the staff in note input, at line `line` of staff 0
muse::Ret Engraving_TupletTests::clickNote(Score* score, const Fraction& tick, int line, bool beyondScore)
{
    Position pos;
    pos.segment = score->tick2segment(tick, false, SegmentType::ChordRest);
    pos.staffIdx = 0;
    pos.line = line;
    pos.beyondScore = beyondScore;
    return score->transactionManager()->transaction(TranslatableString::untranslatable("Pending tuplet tests"), [&](Transaction& tx) {
        NoteInput::putNote(tx, score, pos, false);
    });
}

// like a tuplet command in By duration or Rhythm input, for any ratio
void Engraving_TupletTests::setPendingTuplet(Score* score, const Fraction& ratio, bool durationAsSubdivision)
{
    setPendingTriplet(score, durationAsSubdivision);
    InputState& is = score->inputState();
    PendingTuplet pending = *is.pendingTuplet();
    pending.ratio = ratio;
    is.setPendingTuplet(pending);
}

// quarters in voice 2, as after a switch to voice 1: the selection is in voice 2, and voice 1 has an
// input position on every beat
void Engraving_TupletTests::enterVoice2Quarters(Score* score)
{
    InputState& is = score->inputState();
    is.setTrack(1);
    is.setSegment(score->tick2segment(Fraction(0, 1), false, SegmentType::ChordRest));
    for (int i = 0; i < 4; ++i) {
        pressDuration(score, DurationType::V_QUARTER);
    }
    is.setTrack(0);
    is.setSegment(score->tick2segment(Fraction(0, 1), false, SegmentType::ChordRest));
}

void Engraving_TupletTests::enterNote(Score* score, int pitch, bool addToChord)
{
    score->transactionManager()->transaction(TranslatableString::untranslatable("Pending tuplet tests"), [&](Transaction& tx) {
        NoteVal nval(pitch);
        NoteInput::addPitch(tx, score, nval, addToChord);
    });
}

// a key played on a MIDI keyboard or the Piano keyboard panel
muse::Ret Engraving_TupletTests::playMidiNote(Score* score, int pitch)
{
    return score->transactionManager()->transaction(TranslatableString::untranslatable("Pending tuplet tests"), [&](Transaction& tx) {
        NoteInput::addMidiPitch(tx, score, pitch, false, false);
    });
}

// R (repeat) in note input
void Engraving_TupletTests::repeatChord(Score* score, const Chord* chord)
{
    score->transactionManager()->transaction(TranslatableString::untranslatable("Pending tuplet tests"), [&](Transaction& tx) {
        NoteInput::repeatChord(tx, score, chord);
    });
}

// a quarter (a chord of `notes`), and a triplet waiting on beat 2, sized by `duration`
MasterScore* Engraving_TupletTests::tripletAfterQuarterScore(NoteEntryMethod method, DurationType duration,
                                                             const std::vector<NoteVal>& notes)
{
    MasterScore* score = pendingTupletScore(method);
    if (!score) {
        return nullptr;
    }
    score->inputState().setNotes(notes);
    pressDuration(score, DurationType::V_QUARTER);
    setPendingTriplet(score, true);
    score->inputState().setDuration(duration);
    return score;
}

// a full last measure C D E F, the input position past the end of the score, and a triplet waiting there, sized by
// `duration`
MasterScore* Engraving_TupletTests::tripletBeyondScoreScore(DurationType duration)
{
    MasterScore* score = pendingTupletScore(NoteEntryMethod::BY_DURATION);
    if (!score) {
        return nullptr;
    }
    InputState& is = score->inputState();
    is.setSegment(score->lastMeasure()->first(SegmentType::ChordRest));
    for (int pitch : { 60, 62, 64, 65 }) {
        enterNote(score, pitch);
    }
    is.setDuration(duration);
    setPendingTriplet(score, true);
    return score;
}

// the drum set in Rhythm input, and an eighth triplet waiting at the start of voice 1
MasterScore* Engraving_TupletTests::drumTripletScore()
{
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + "tupletDrums.mscx");
    if (!score) {
        return nullptr;
    }
    InputState& is = score->inputState();
    is.setTrack(0);
    is.setSegment(score->tick2segment(Fraction(0, 1), false, SegmentType::ChordRest));
    is.setNoteEntryMode(true);
    is.setNoteEntryMethod(NoteEntryMethod::RHYTHM);
    is.setDuration(DurationType::V_EIGHTH);
    setPendingTriplet(score, true);
    return score;
}

int Engraving_TupletTests::unmappedDrumPitch(const Score* score)
{
    int pitch = 0;
    while (score->inputState().drumset()->isValid(pitch)) {
        ++pitch;
    }
    return pitch;
}

// staff 0 as a guitar TAB staff, in Rhythm input
MasterScore* Engraving_TupletTests::pendingTupletTabScore()
{
    MasterScore* score = pendingTupletScore(NoteEntryMethod::RHYTHM);
    if (!score) {
        return nullptr;
    }
    Staff* staff = score->staff(0);
    staff->setStaffType(Fraction(0, 1), *StaffType::preset(StaffTypes::TAB_6COMMON));
    int strings[] = { 40, 45, 50, 55, 59, 64 };
    staff->part()->instrument()->setStringData(StringData(24, 6, strings));
    return score;
}

void Engraving_TupletTests::addFret(Score* score, int fret)
{
    score->transactionManager()->transaction(TranslatableString::untranslatable("Pending tuplet tests"), [&](Transaction& tx) {
        NoteInput::addFret(tx, score, fret);
    });
}

void Engraving_TupletTests::pressDot(Score* score, int dots)
{
    score->transactionManager()->transaction(TranslatableString::untranslatable("Pending tuplet tests"), [&](Transaction& tx) {
        NoteInput::toggleDots(tx, score, dots);
    });
}

// a letter in note input: `note` 0 (C) to 6 (B), added to the selected chord with `addToChord`
muse::Ret Engraving_TupletTests::enterLetter(Score* score, int note, bool addToChord)
{
    NoteInputParams params;
    EXPECT_TRUE(NoteInput::resolveNoteInputParams(score, note, addToChord, params));
    return score->transactionManager()->transaction(TranslatableString::untranslatable("Pending tuplet tests"), [&](Transaction& tx) {
        NoteInput::addPitch(tx, score, params, addToChord, false);
    });
}

muse::Ret Engraving_TupletTests::enterRest(Score* score)
{
    return score->transactionManager()->transaction(TranslatableString::untranslatable("Pending tuplet tests"), [&](Transaction& tx) {
        score->enterRest(tx, score->inputState().duration());
    });
}

// a drum by its shortcut: 38 (snare) goes in voice 1, 36 (bass drum) in voice 2
void Engraving_TupletTests::enterDrum(Score* score, int drumPitch)
{
    score->transactionManager()->transaction(TranslatableString::untranslatable("Pending tuplet tests"), [&](Transaction& tx) {
        NoteInput::addPitch(tx, score, NoteInputParams { 0, drumPitch }, false, false);
    });
}

// like a tuplet command in By note name input
bool Engraving_TupletTests::waitForTuplet(Score* score, bool durationAsSubdivision, const Fraction& ratio)
{
    PendingTuplet pending;
    pending.ratio = ratio;
    pending.numberType = TupletNumberType::SHOW_NUMBER;
    pending.bracketType = TupletBracketType::AUTO_BRACKET;
    pending.autoBaseLen = true;
    pending.durationAsSubdivision = durationAsSubdivision;
    return NoteInput::setPendingTuplet(score, pending);
}

// in By note name input, `duration`, then a tuplet command: the tuplet waits at the start
MasterScore* Engraving_TupletTests::noteNameTupletScore(const TDuration& duration, bool durationAsSubdivision)
{
    MasterScore* score = pendingTupletScore(NoteEntryMethod::BY_NOTE_NAME);
    if (!score) {
        return nullptr;
    }
    score->inputState().setDuration(duration);
    if (!waitForTuplet(score, durationAsSubdivision)) {
        delete score;
        return nullptr;
    }
    return score;
}

// in By note name input, a half and a quarter: the input position on beat 4, the input duration a quarter
MasterScore* Engraving_TupletTests::noteNameBeat4Score()
{
    MasterScore* score = pendingTupletScore(NoteEntryMethod::BY_NOTE_NAME);
    if (!score) {
        return nullptr;
    }
    InputState& is = score->inputState();
    is.setDuration(DurationType::V_HALF);
    enterLetter(score);
    is.setDuration(DurationType::V_QUARTER);
    enterLetter(score);
    return score;
}

// the drum set in By note name input, the input at the start of voice 1
MasterScore* Engraving_TupletTests::drumScore()
{
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + "tupletDrums.mscx");
    if (!score) {
        return nullptr;
    }
    InputState& is = score->inputState();
    is.setTrack(0);
    is.setSegment(score->tick2segment(Fraction(0, 1), false, SegmentType::ChordRest));
    is.setNoteEntryMode(true);
    is.setNoteEntryMethod(NoteEntryMethod::BY_NOTE_NAME);
    return score;
}

// `outer`, triplet, `inner`, triplet: an `inner` triplet waiting in the first note of an `outer` triplet
MasterScore* Engraving_TupletTests::nestedPendingTupletScore(const TDuration& outer,
                                                             const TDuration& inner)
{
    MasterScore* score = noteNameTupletScore(outer, true);
    if (!score) {
        return nullptr;
    }
    score->inputState().setDuration(inner);
    if (!waitForTuplet(score, true)) {
        delete score;
        return nullptr;
    }
    return score;
}
}
