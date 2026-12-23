#pragma once
#include "roster.hpp"

// Stable model IDs as in roster.hpp. One sentence per input.
inline constexpr const char* attackHints[][3]={
 {"Focus a plasma beam on the reticle.","Send a double ripple out from your feet.","Shatter a sphere around you."},
 {"Fire a timed burst downrange.","Spread nine tracers across a wide arc.","Launch a frontal barrage of ion bolts."},
 {"Corrode the impact area in four pulses.","Cross two sweeping scythes in front of you.","Open five petals of venom around you."},
 {"Bank your shot off nearby surfaces.","Sweep a blade around your body.","Unfurl a rotating ring of blades."},
 {"Breathe fire in a widening cone.","Sweep the area ahead with a wingbeat.","Scatter eight solar prominences."},
 {"Bore through successive layers.","Drive both fists into the ground.","Split the ground in a straight line."},
 {"Mark a target for a delayed rupture.","Unwind a spiral of shadow.","Close a ring of darkness on your enemies."},
 {"Launch a spinning shell that bursts into spokes.","Roll a widening wheel of force forward.","Lay twin tracks of rippling shock."},
 {"Send three sonic waves from the target.","Crush a point between closing pincers.","Send a broad wall of water ahead."},
 {"Arc between nearby objects.","Raise an electrified octagonal cage.","Fork lightning into a forward fan."},
 {"Fire a narrow magnetic dart along parallel rails.","Link the corners of a charged square.","Magnetize two opposing banks of targets."},
 {"Cut a vertical line through the target.","Stitch a zigzag across the ground.","Draw a cross with four bright cuts."},
 {"Fire an ember that sheds burning feathers.","Sweep ashes outward in twin spirals.","Raise a crown of ten fiery plumes."},
 {"Snap three sets of jaws in quick succession.","Howl in three widening rows.","Open three gates in a frontal arc."},
 {"Drive a lance into a five-pointed star.","Release two staggered pairs of hoofprints.","Rain stars onto a field ahead."},
 {"Lob a slow, heavy shell for a wide blast.","Fire a close-range cloud of shrapnel.","Blast three fields along the hull axis."},
 {"Send a torpedo with two trailing wakes.","Alternate missiles from port and starboard.","Drop a ring of six depth charges."},
 {"Sweep machine-gun fire from two hardpoints.","Bracket the reticle with four rockets.","Strafe a wide strip across the reticle."},
 {"Leave a slowly expanding blot of ink.","Whip two tentacles across your path.","Extend a comb of writhing tentacles."},
 {"Drill into the impact point in three steps.","Wind a spiral inward like a shell.","Draw a spiral of foam around you."},
 {"Converge three eyes on the target.","Cast a radiating web of sight lines.","Focus a circle of twelve eyes."},
 {"Fan barbs out horizontally from your aim.","Fire a hedgehog of spikes in all directions.","Raise two staggered rows of thorns."},
 {"Sear a trail leading back from the impact.","Sweep two plasma wings out to the sides.","Spread ribbons of plasma across both wings."},
 {"Split one beam in three at the contact point.","Refract six rays around your line of sight.","Explode into a six-pointed crystal star."},
 {"Fire a pair of piercing fangs.","Clamp your jaws around a point ahead.","Tear open a chain of alternating rifts."},
 {"Send a hooked blade out and back.","Reap a broad crescent in front of you.","Carve a semicircle of spectral scythes."},
 {"Release three wisps that bloom in sequence.","Sweep two lanterns around a glowing circle.","Light seven lanterns in a protective ring."},
 {"Pierce a narrow lane with a spectral spear.","Slam a shield into the space ahead.","Ride a lance of light straight ahead."},
 {"Deal three cards in a rising fan.","Bounce a line of jacks down the floor.","Burst into four pairs of dancing stars."},
 {"Bark in short, expanding sound waves.","Throw a ball that bounces twice.","Project a deep cone of sound."},
 {"Flick a pawprint at close range.","Rake three parallel lines across the target.","Stamp a grid of nine pawprints."},
 {"Breathe a short blast of freezing shards.","Kick an arc of snow apart underfoot.","Scatter shards in a six-armed snowflake."},
 {"Unspool a yarn ball that tangles on impact.","Whip your tail in an expanding circle.","Unravel a looping ring of yarn."}
};
static_assert(std::size(attackHints)==heroCount);
