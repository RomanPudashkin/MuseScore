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

#include "stavesharingtests.h"

namespace mu::engraving {
void Engraving_StaveSharingTests::collectSharedAndOriginParts(MasterScore* score, SharedPart** sharedPart, std::vector<Part*>& originParts)
{
    *sharedPart = nullptr;
    originParts.clear();

    for (Part* part : score->parts()) {
        if (part->isSharedPart()) {
            *sharedPart = toSharedPart(part);
        } else if (part->sharedPart()) {
            originParts.push_back(part);
        }
    }
}

bool Engraving_StaveSharingTests::checkSharedPartExist(SharedPart* sharedPart, const std::vector<Part*>& originParts)
{
    if (!(sharedPart && sharedPart->originParts() == originParts)) {
        return false;
    }

    for (Part* part : originParts) {
        if (part->sharedPart() != sharedPart) {
            return false;
        }
    }

    return true;
}

bool Engraving_StaveSharingTests::checkSharedPartNotExist(SharedPart* sharedPart, const std::vector<Part*>& originParts)
{
    if (sharedPart) {
        return false;
    }

    for (Part* part : originParts) {
        if (part->sharedPart()) {
            return false;
        }
    }

    return true;
}

std::vector<Fraction> Engraving_StaveSharingTests::userModifiedStaveSharingTicks(const Score* score, const SharedPart* sharedPart)
{
    std::vector<Fraction> ticks;
    for (const auto& [tick, state] : sharedPart->staveSharingStatesBetweenTicks(Fraction(0, 1), score->endTick())) {
        if (state.isUserModified()) {
            ticks.push_back(tick);
        }
    }
    return ticks;
}

void Engraving_StaveSharingTests::checkSharedKeysMatchOrigins(const SharedPart* sharedPart, const Fraction& tick)
{
    // Each shared staff in use should show the same written key as the origin part mapped to its first voice
    size_t checkedStaves = 0;
    for (const Staff* sharedStaff : sharedPart->staves()) {
        const Part* originPart = sharedPart->originPartForStaff(sharedStaff->idx(), tick);
        if (!originPart) {
            continue;
        }

        ++checkedStaves;
        EXPECT_EQ(sharedStaff->key(tick), originPart->staff(0)->key(tick))
            << "shared staff " << sharedStaff->idx() << " at tick " << tick.ticks();
    }

    EXPECT_GT(checkedStaves, 0);
}

void Engraving_StaveSharingTests::toggleConcertPitch(MasterScore* score)
{
    for (bool concertPitch : { true, false }) {
        score->startCmd(muse::TranslatableString::untranslatable("Toggle concert pitch"));
        score->cmdConcertPitchChanged(concertPitch);
        score->endCmd();
    }
}

std::vector<EngravingItem*> Engraving_StaveSharingTests::sharedUserClefKeyTimeSigs(MasterScore* score, const SharedPart* sharedPart)
{
    std::vector<EngravingItem*> items;
    for (Segment* seg = score->firstSegment(SegmentType::Clef | SegmentType::KeySig | SegmentType::TimeSig); seg;
         seg = seg->next1(SegmentType::Clef | SegmentType::KeySig | SegmentType::TimeSig)) {
        if (seg->header()) {
            continue;
        }
        for (const Staff* staff : sharedPart->staves()) {
            EngravingItem* item = seg->element(staff2track(staff->idx()));
            if (item && !item->generated()) {
                items.push_back(item);
            }
        }
    }
    return items;
}

const Chord* Engraving_StaveSharingTests::chordInMeasure(const Measure* m, track_idx_t track)
{
    const Segment* seg = m ? m->first(SegmentType::ChordRest) : nullptr;
    const EngravingItem* item = seg ? seg->element(track) : nullptr;
    return item && item->isChord() ? toChord(item) : nullptr;
}

std::vector<int> Engraving_StaveSharingTests::chordPitchesInMeasure(const Measure* m, track_idx_t track)
{
    const Chord* chord = chordInMeasure(m, track);
    std::vector<int> pitches;
    if (chord) {
        for (const Note* note : chord->notes()) {
            pitches.push_back(note->pitch());
        }
    }
    std::sort(pitches.begin(), pitches.end());
    return pitches;
}

std::vector<String> Engraving_StaveSharingTests::staveSharingLabelTexts(const Measure* m, track_idx_t track)
{
    const Segment* seg = m ? m->first(SegmentType::ChordRest) : nullptr;
    std::vector<String> texts;
    if (seg) {
        for (const EngravingItem* item : seg->annotations()) {
            if (item->isStaveSharingLabel() && item->track() == track) {
                texts.push_back(toStaveSharingLabel(item)->xmlText());
            }
        }
    }
    return texts;
}

void Engraving_StaveSharingTests::setUserTrackMap(MasterScore* score, SharedPart* sharedPart, Measure* m, const SharedTrackMap& userTrackMap)
{
    Segment* seg = m->first(SegmentType::ChordRest);
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Stave sharing tests"), [&](Transaction& tx) {
        EditStaveSharing::addStaveSharingChange(tx, seg, sharedPart, false);
        for (const auto& [originTrack, sharedTrack] : userTrackMap) {
            EditStaveSharing::setTrackMapping(tx, seg, sharedPart, originTrack, sharedTrack);
        }
    });
    score->doLayout();
}

// Adds a user track map change at the start of the given measure which runs to the end of the score
void Engraving_StaveSharingTests::setUserTrackMapToEndOfScore(MasterScore* score, SharedPart* sharedPart, Measure* m, const SharedTrackMap& userTrackMap)
{
    Segment* seg = m->first(SegmentType::ChordRest);
    const staff_idx_t sharedStartStaff = sharedPart->staff(0)->idx();
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Stave sharing tests"), [&](Transaction& tx) {
        EditStaveSharing::addStaveSharingChangeToRange(tx, seg, nullptr, sharedStartStaff, sharedStartStaff + sharedPart->nstaves(), false);
        for (const auto& [originTrack, sharedTrack] : userTrackMap) {
            EditStaveSharing::setTrackMapping(tx, seg, sharedPart, originTrack, sharedTrack);
        }
    });
    score->doLayout();
}

// Reads a score of 5 measures, each on its own system, with stave sharing enabled. The 2 flutes are in unison
// from measure 3 to the end of the score, playing quarter notes on pitch 77 in measures 4 and 5
MasterScore* Engraving_StaveSharingTests::readFlutesInUnisonFromMeasure3()
{
    MasterScore* score = ScoreRW::readScore(STAVE_SHARING_DIR + u"staveSharing_15.mscx");
    if (!score) {
        return nullptr;
    }
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Enable stave sharing"), [&](Transaction& tx) {
        EditStaveSharing::toggleStaveSharing(tx, score, true);
    });

    SharedPart* sharedPart = nullptr;
    std::vector<Part*> originParts;
    collectSharedAndOriginParts(score, &sharedPart, originParts);
    if (originParts.size() != 2) {
        delete score;
        return nullptr;
    }

    // In the file, flute 2 rests in measure 4 and flute 1 rests in measure 5
    const track_idx_t flute1 = staff2track(originParts.at(0)->staff(0)->idx());
    const track_idx_t flute2 = staff2track(originParts.at(1)->staff(0)->idx());
    score->startCmd(muse::TranslatableString::untranslatable("Add notes"));
    for (const auto& [measure, track] : { std::pair { score->crMeasure(3), flute2 }, std::pair { score->crMeasure(4), flute1 } }) {
        for (int beat = 0; beat < 4; ++beat) {
            Segment* seg = score->tick2segment(measure->tick() + Fraction(beat, 4), true, SegmentType::ChordRest);
            score->setNoteRest(seg, track, NoteVal(77), Fraction(1, 4));
        }
    }
    score->endCmd();
    score->doLayout();

    return score;
}

// Each origin chord/rest in the measure should be mirrored, with the same duration, on the shared track it is mapped to
void Engraving_StaveSharingTests::expectMirroredOnSharedTracks(const Measure* m, const SharedTrackMap& trackMap)
{
    for (const auto& [originTrack, sharedTrack] : trackMap) {
        for (const Segment* seg = m->first(SegmentType::ChordRest); seg; seg = seg->next(SegmentType::ChordRest)) {
            const EngravingItem* originItem = seg->element(originTrack);
            if (!originItem) {
                continue;
            }
            const EngravingItem* sharedItem = seg->element(sharedTrack);
            const bool isMirrored = sharedItem && sharedItem->isChordRest();
            EXPECT_TRUE(isMirrored) << "Origin track " << originTrack << ", tick " << seg->tick().toString().toStdString();
            if (isMirrored) {
                EXPECT_EQ(toChordRest(sharedItem)->ticks(), toChordRest(originItem)->ticks())
                    << "Origin track " << originTrack << ", tick " << seg->tick().toString().toStdString();
            }
        }
    }
}

const Staff* Engraving_StaveSharingTests::sharedStaffForOrigin(const SharedPart* sharedPart, const Staff* originStaff, const Fraction& tick)
{
    const StaveSharingState& state = sharedPart->staveSharingStateAtTick(tick);
    const track_idx_t sharedTrack = muse::value(state.sharedTrackMap(), staff2track(originStaff->idx()), muse::nidx);
    return sharedTrack != muse::nidx ? originStaff->score()->staff(track2staff(sharedTrack)) : nullptr;
}

void Engraving_StaveSharingTests::expectLaidOut(const Segment* seg, const EngravingItem* item)
{
    EXPECT_TRUE(seg->enabled()) << item->typeName() << " segment disabled on track " << item->track() << " at tick "
                                << seg->tick().toString().toStdString();
    EXPECT_FALSE(item->ldata()->bbox().isEmpty()) << item->typeName() << " not laid out on track " << item->track() << " at tick "
                                                  << seg->tick().toString().toStdString();
}

void Engraving_StaveSharingTests::expectClefAt(const Measure* measure, const Fraction& tick, track_idx_t track, ClefType expectedType)
{
    const Segment* seg = measure->findSegment(SegmentType::Clef, tick);
    const EngravingItem* clef = seg ? seg->element(track) : nullptr;
    EXPECT_TRUE(clef && clef->isClef()) << "No clef on track " << track << " at tick " << tick.toString().toStdString();
    if (clef && clef->isClef()) {
        EXPECT_EQ(toClef(clef)->clefType(), expectedType) << "Track " << track << " at tick " << tick.toString().toStdString();
        expectLaidOut(seg, clef);
    }
}

void Engraving_StaveSharingTests::expectKeySigAt(const Measure* measure, const Fraction& tick, track_idx_t track, Key expectedKey)
{
    const Segment* seg = measure->findSegment(SegmentType::KeySig, tick);
    const EngravingItem* keySig = seg ? seg->element(track) : nullptr;
    EXPECT_TRUE(keySig && keySig->isKeySig()) << "No key signature on track " << track << " at tick " << tick.toString().toStdString();
    if (keySig && keySig->isKeySig()) {
        EXPECT_EQ(toKeySig(keySig)->key(), expectedKey) << "Track " << track << " at tick " << tick.toString().toStdString();
        expectLaidOut(seg, keySig);
    }
}

void Engraving_StaveSharingTests::expectKeySigAt(const Measure* measure, track_idx_t track, Key expectedKey)
{
    expectKeySigAt(measure, measure->tick(), track, expectedKey);
}

void Engraving_StaveSharingTests::addSharingChange(MasterScore* score, Segment* seg, SharedPart* sharedPart, const SharedTrackMap& trackMap)
{
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Add stave sharing change"), [&](Transaction& tx) {
        EditStaveSharing::addStaveSharingChange(tx, seg, sharedPart, false);
        for (const auto& [originTrack, sharedTrack] : trackMap) {
            EditStaveSharing::setTrackMapping(tx, seg, sharedPart, originTrack, sharedTrack);
        }
    });
    score->doLayout();
}

void Engraving_StaveSharingTests::toggleStaveSharing(MasterScore* score, bool enable)
{
    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Toggle stave sharing"), [&](Transaction& tx) {
        EditStaveSharing::toggleStaveSharing(tx, score, enable);
    });
    score->doLayout();
}

void Engraving_StaveSharingTests::expectGeneratedItemAt(const Measure* measure, SegmentType segType, const Fraction& tick, track_idx_t track)
{
    const Segment* seg = measure->findSegment(segType, tick);
    const EngravingItem* item = seg ? seg->element(track) : nullptr;
    ASSERT_TRUE(item) << "Nothing on track " << track << " at tick " << tick.toString().toStdString();
    EXPECT_TRUE(item->generated()) << item->typeName() << " on track " << track << " at tick " << tick.toString().toStdString();
    EXPECT_TRUE(seg->enabled()) << item->typeName() << " on track " << track << " at tick " << tick.toString().toStdString();
}

void Engraving_StaveSharingTests::expectTimeSigAt(const Measure* measure, track_idx_t track, const Fraction& expectedSig)
{
    const Segment* seg = measure->findSegment(SegmentType::TimeSig, measure->tick());
    const EngravingItem* timeSig = seg ? seg->element(track) : nullptr;
    EXPECT_TRUE(timeSig && timeSig->isTimeSig()) << "No time signature on track " << track << " at tick "
                                                 << measure->tick().toString().toStdString();
    if (timeSig && timeSig->isTimeSig()) {
        EXPECT_EQ(toTimeSig(timeSig)->sig(), expectedSig) << "Track " << track << " at tick " << measure->tick().toString().toStdString();
        expectLaidOut(seg, timeSig);
    }
}

void Engraving_StaveSharingTests::expectNoGeneratedClefKeyTimeSigsMidSystem(const Score* score, const std::vector<Staff*>& staves)
{
    // System headers and trailers (courtesies) are expected to be generated
    for (const Measure* m = score->firstMeasure(); m; m = m->nextMeasure()) {
        for (const Segment& seg : m->segments()) {
            if (!seg.isType(SegmentType::Clef | SegmentType::KeySig | SegmentType::TimeSig) || seg.trailer()
                || (seg.header() && m->isFirstInSystem())) {
                continue;
            }
            for (const Staff* staff : staves) {
                const EngravingItem* item = seg.element(staff2track(staff->idx()));
                EXPECT_FALSE(item && item->generated())
                    << "Generated " << seg.subTypeName() << " in measure " << m->measureNumber() + 1 << " on staff " << staff->idx();
            }
        }
    }
}

void Engraving_StaveSharingTests::expectNoStaleHeaderKeySigs(const Score* score)
{
    for (const Measure* m = score->firstMeasure(); m; m = m->nextMeasure()) {
        if (m->isFirstInSystem()) {
            continue;
        }
        for (const Segment& seg : m->segments()) {
            if (!seg.isKeySigType() || !seg.header() || !seg.enabled()) {
                continue;
            }
            for (staff_idx_t staffIdx = 0; staffIdx < score->nstaves(); ++staffIdx) {
                const EngravingItem* item = seg.element(staff2track(staffIdx));
                EXPECT_FALSE(item && item->generated())
                    << "Header key signature in measure " << m->measureNumber() + 1 << " on staff " << staffIdx;
            }
        }
    }
}

std::vector<Staff*> Engraving_StaveSharingTests::originStaves(const std::vector<Part*>& originParts)
{
    std::vector<Staff*> staves;
    for (const Part* part : originParts) {
        muse::join(staves, part->staves());
    }
    return staves;
}

void Engraving_StaveSharingTests::stretchBars1And2OntoFirstSystem(MasterScore* score)
{
    // Bars 1 & 2 on the first system, bars 3 & 4 on the second
    Measure* m1 = score->crMeasure(0);
    Measure* m2 = score->crMeasure(1);
    Measure* m3 = score->crMeasure(2);
    Measure* m4 = score->crMeasure(3);
    for (double stretch : { 3.0, 4.0, 5.0, 6.0, 8.0 }) {
        score->startCmd(muse::TranslatableString::untranslatable("Stretch bars 1 & 2"));
        m1->undoChangeProperty(Pid::USER_STRETCH, stretch);
        m2->undoChangeProperty(Pid::USER_STRETCH, stretch);
        score->endCmd();
        if (m3->isFirstInSystem() && m1->system() == m2->system() && m3->system() == m4->system()) {
            break;
        }
    }
    ASSERT_TRUE(m3->isFirstInSystem() && m1->system() == m2->system() && m3->system() == m4->system());
}

void Engraving_StaveSharingTests::setTrackMappingStave(MasterScore* score, Segment* seg, SharedPart* sharedPart, track_idx_t originTrack,
                                                       staff_idx_t sharedStaffIdx)
{
    // Like StaveSharingChangePopupModel::setTrackMappingStave: keep the voice, change the staff, in its own command
    const SharedTrackMap& trackMap = sharedPart->staveSharingStateAtTick(seg->tick()).sharedTrackMap();
    const track_idx_t currentSharedTrack = trackMap.at(originTrack);
    const track_idx_t newSharedTrack = staff2track(sharedPart->staff(sharedStaffIdx)->idx(), track2voice(currentSharedTrack));

    score->transactionManager()->transaction(muse::TranslatableString::untranslatable("Change stave sharing mapping"),
                                             [&](Transaction& tx) {
        EditStaveSharing::setTrackMapping(tx, seg, sharedPart, originTrack, newSharedTrack);
    });
    score->doLayout();
}
}
