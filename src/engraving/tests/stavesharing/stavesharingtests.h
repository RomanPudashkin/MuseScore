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

#include <algorithm>

#include "engraving/dom/beam.h"
#include "engraving/dom/chord.h"
#include "engraving/dom/factory.h"
#include "engraving/dom/keysig.h"
#include "engraving/dom/measure.h"
#include "engraving/dom/note.h"
#include "engraving/dom/part.h"
#include "engraving/dom/segment.h"
#include "engraving/dom/sharedpart.h"
#include "engraving/dom/tie.h"
#include "engraving/dom/timesig.h"
#include "engraving/dom/staff.h"
#include "engraving/dom/tuplet.h"
#include "engraving/dom/stavesharingchange.h"
#include "engraving/dom/stavesharinglabel.h"
#include "engraving/dom/system.h"

#include "engraving/editing/editclef.h"
#include "engraving/editing/editkeysig.h"
#include "engraving/editing/editstavesharing.h"
#include "engraving/editing/edittimesig.h"
#include "engraving/editing/flip.h"
#include "engraving/editing/noteinput.h"
#include "engraving/editing/splitjoinmeasure.h"
#include "engraving/editing/transaction/transaction.h"

#include "global/async/asyncable.h"

#include "utils/scorerw.h"
#include "utils/scorecomp.h"

namespace mu::engraving {
static const muse::io::path_t STAVE_SHARING_DIR("stavesharing_data/");

class Engraving_StaveSharingTests : public ::testing::Test, public muse::async::Asyncable
{
public:
    static void collectSharedAndOriginParts(MasterScore* score, SharedPart** sharedPart, std::vector<Part*>& originParts);
    static bool checkSharedPartExist(SharedPart* sharedPart, const std::vector<Part*>& originParts);
    static bool checkSharedPartNotExist(SharedPart* sharedPart, const std::vector<Part*>& originParts);
    static std::vector<Fraction> userModifiedStaveSharingTicks(const Score* score, const SharedPart* sharedPart);
    static void checkSharedKeysMatchOrigins(const SharedPart* sharedPart, const Fraction& tick);
    static void toggleConcertPitch(MasterScore* score);
    static std::vector<EngravingItem*> sharedUserClefKeyTimeSigs(MasterScore* score, const SharedPart* sharedPart);
    static const Chord* chordInMeasure(const Measure* m, track_idx_t track);
    static std::vector<int> chordPitchesInMeasure(const Measure* m, track_idx_t track);
    static std::vector<String> staveSharingLabelTexts(const Measure* m, track_idx_t track);
    static void setUserTrackMap(MasterScore* score, SharedPart* sharedPart, Measure* m, const SharedTrackMap& userTrackMap);
    static void setUserTrackMapToEndOfScore(MasterScore* score, SharedPart* sharedPart, Measure* m, const SharedTrackMap& userTrackMap);
    static MasterScore* readFlutesInUnisonFromMeasure3();
    static void expectMirroredOnSharedTracks(const Measure* m, const SharedTrackMap& trackMap);
    static const Staff* sharedStaffForOrigin(const SharedPart* sharedPart, const Staff* originStaff, const Fraction& tick);
    static void expectLaidOut(const Segment* seg, const EngravingItem* item);
    static void expectClefAt(const Measure* measure, const Fraction& tick, track_idx_t track, ClefType expectedType);
    static void expectKeySigAt(const Measure* measure, const Fraction& tick, track_idx_t track, Key expectedKey);
    static void expectKeySigAt(const Measure* measure, track_idx_t track, Key expectedKey);
    static void addSharingChange(MasterScore* score, Segment* seg, SharedPart* sharedPart, const SharedTrackMap& trackMap);
    static void toggleStaveSharing(MasterScore* score, bool enable);
    static void expectGeneratedItemAt(const Measure* measure, SegmentType segType, const Fraction& tick, track_idx_t track);
    static void expectTimeSigAt(const Measure* measure, track_idx_t track, const Fraction& expectedSig);
    static void expectNoGeneratedClefKeyTimeSigsMidSystem(const Score* score, const std::vector<Staff*>& staves);
    static void expectNoStaleHeaderKeySigs(const Score* score);
    static std::vector<Staff*> originStaves(const std::vector<Part*>& originParts);
    static void stretchBars1And2OntoFirstSystem(MasterScore* score);
    static void setTrackMappingStave(MasterScore* score, Segment* seg, SharedPart* sharedPart, track_idx_t originTrack,
                                     staff_idx_t sharedStaffIdx);
};
}
