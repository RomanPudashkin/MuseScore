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

#include "playbackeventsrenderingtests.h"

using namespace muse;
using namespace muse::mpe;

namespace mu::engraving {
void Engraving_PlaybackEventsRendererTests::SetUp()
{
    m_dummyPatternSegment.arrangementPattern
        = muse::mpe::tests::createArrangementPattern(HUNDRED_PERCENT /*duration_factor*/, 0 /*timestamp_offset*/);
    m_dummyPatternSegment.pitchPattern = muse::mpe::tests::createSimplePitchPattern(0 /*increment_pitch_diff*/);
    m_dummyPatternSegment.expressionPattern = muse::mpe::tests::createSimpleExpressionPattern(dynamicLevelFromType(muse::mpe::DynamicType::Natural));
    m_dummyPattern.emplace(0, m_dummyPatternSegment);

    m_defaultProfile = std::make_shared<ArticulationsProfile>();
}

const Chord* Engraving_PlaybackEventsRendererTests::findChord(const Score* score, int tick, track_idx_t track) const
{
    for (MeasureBase* mb = score->first(); mb; mb = mb->next()) {
        if (!mb->isMeasure()) {
            continue;
        }

        const Chord* chord = toMeasure(mb)->findChord(Fraction::fromTicks(tick), track);
        if (chord) {
            return chord;
        }
    }

    return nullptr;
}
}
