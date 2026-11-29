#pragma once

/**
    What time it is, in seconds, whatever the host thinks it is sending.

    **FFGL never says what unit `SetTime` arrives in, and hosts disagree.**
    Resolume sends *milliseconds* -- measured live at 20.0 per frame at its 50fps,
    and the SDK's own Particles sample divides by 1000 -- while an offline harness
    naturally sends seconds. Reading the value raw is exactly right on the host
    that gets tested and a thousand times fast on the host that matters, which is
    precisely how this stays hidden until someone loads the plugin in Arena and
    every animation is a strobe.

    The fleet paid for this once already: the same bug was repaired across
    fourteen repos after the fact.

    ## Measured, not guessed

    Carried from flipbook via graticule, needle and copperlist, whose earlier version guessed the unit from the
    magnitude of one frame delta and had three holes: a delta between 0.5 and 2.0
    decided nothing, a burst of sub-millisecond frames at load -- a thumbnail
    render on a quick GPU -- locked it to "seconds" for the session, and while
    undecided it assumed seconds, which is the millisecond host's wrong answer.

    So this measures. `steady_clock` says how much real time passed, the host says
    how much host time passed, and the ratio names the unit outright. Nothing
    plausible sits between 1 and 1000, so both bands are wide and a frame fitting
    neither does not vote at all. Several frames must agree before it locks, so
    one odd frame -- the first after a seek -- cannot decide it alone.

    Until it is settled, and for a host that never calls `SetTime`, the real
    clock is used: wrong in origin, right in rate.

    ## The switch is not a seek

    The frame the unit is decided on is the frame the reading changes from
    the real clock (seconds since the first frame, a fraction of a second by
    then) to the host's (Resolume's ~88,000 to 499,000 s). Read raw, that was
    a step of the whole host time ACROSS two clocks. The plugin clamps a
    frame's delta to 0.25 s, so the board jumped a quarter of a second of
    flips on that frame; Interval mode took it as its tick and updated at
    once; and the onset floor, which follows the flux by the frame's delta,
    snapped to that one frame's flux, so a quiet rise afterwards fired. So the
    reading carries on from where the real clock left it by that frame's own
    host step, and from then on it is the host's time plus that fixed offset.
    A forced unit (the harness) has no switch and no offset.
    `debugStepAcross` is the negative control; `sftest --hostclock` requires
    it to fail.
*/
namespace splitflap
{
class Clock
{
public:
	/// Call once per frame, before reading `Seconds()`. `hostTime` is whatever
	/// the host last handed to `SetTime`, or negative if it never has.
	void Tick( double hostTime, bool hostTimeSeen );

	/// Elapsed time in real seconds.
	double Seconds() const { return mSeconds; }

	/// "milliseconds", "seconds", or "undecided" -- for the log and the harness.
	const char* Unit() const;

	/// Force a unit, for the offline harness, where guessing is noise.
	void ForceSeconds() { mScale = 1.0; mForced = true; }

	/// Force milliseconds, for the harness to drive the clock the way
	/// Resolume does -- including at Resolume's measured ~499 million ms.
	void ForceMilliseconds() { mScale = 0.001; mForced = true; }

	/// Seconds per host unit: 1.0, 0.001, or 0 while undecided.
	double Scale() const { return mScale; }

	/// The negative control for "the switch is not a seek": the reading jumps
	/// from the real clock to the host's raw time on the frame the unit is
	/// decided, as it did up to v0.1.0. Never set in the plugin.
	bool debugStepAcross = false;

private:
	static constexpr int kVotesNeeded = 4;

	double mScale        = 0.0;///< 0 until decided; then 1.0 or 0.001
	double mOffset       = 0.0;///< seconds added to the host's time from the frame the unit is decided on
	double mSeconds      = 0.0;
	double mWallStart    = -1.0;
	double mLastRaw      = -1.0;
	double mLastWall     = -1.0;
	int    mSecondsVotes = 0;
	int    mMillisVotes  = 0;
	bool   mForced       = false;
};

} // namespace splitflap
