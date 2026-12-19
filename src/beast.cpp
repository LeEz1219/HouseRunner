#include "beast.hpp"
#include "rig.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <iterator>

namespace {
constexpr double Pi = 3.14159265358979323846;
constexpr double Tau = 2. * Pi;

V vec(double x, double y, double z) {
    return {float(x), float(y), float(z)};
}

double Clamp(double a, double lo, double hi) { return std::clamp(a,lo,hi); }
double Max(double a, double b) { return std::max(a,b); }

// Build each part once per pose. All anatomical dimensions in this block
// use millimetres. Only the instance and contact streams use world metres.
struct Rig {
    Beast& beast;
    int toe = 0;
    double BendStart = 1.e10, BendRadius = 1.;

    V WorldVector(V local) const {
        return (beast.right * local.x + beast.forward * local.y + beast.up * local.z) * .001f;
    }

    void Piece(V Center, V A, V B, V C, const V& Dye, double Finish, int Profile)
    {
        if (-Center.y > BendStart)
        {
            // Turn both the rudder and its spines around a shared arc near walls.
            const double Distance = -Center.y - BendStart;
            const double Angle = std::min(Pi * .5, Distance / BendRadius);
            const double Co = std::cos(Angle);
            const double Si = std::sin(Angle);
            const double Extra = Max(0., Distance - Angle * BendRadius);
            const auto Bend = [Co, Si](V point)
            {
                return vec(Co * point.x - Si * point.y, Si * point.x + Co * point.y, point.z);
            };
            Center = vec(BendRadius + (Center.x - BendRadius) * Co + Extra,
                -BendStart + (Center.x - BendRadius) * Si, Center.z);
            A = Bend(A);
            B = Bend(B);
            C = Bend(C);
        }

        // The vertex shader interprets each 8-unit interval as one profile.
        // The remainder encodes surface roughness or emission above 1.
        beast.parts.push_back({beast.root + WorldVector(Center),
                               WorldVector(A), WorldVector(B), WorldVector(C),
                               Dye, float(Finish + 8. * Profile)});
    }

    void Oval(V Center, double Width, double Depth, double Height, V Dye, double Finish = .48,
              double Pitch = 0., double Yaw = 0., int Profile = 0)
    {
        const V U = vec(std::cos(Yaw), std::sin(Yaw), 0.);
        const V D = vec(-U.y * std::cos(Pitch), U.x * std::cos(Pitch), std::sin(Pitch));
        Piece(Center, U * Width, D * Depth, cross(U, D) * Height, Dye, Finish, Profile);
    }

    void Form(V A, V B, double Width, double Depth, V Dye, int Profile = 0,
              double Finish = .47, V Bow = vec(0., 1., 0.))
    {
        const V Line = B - A;
        const V U = unit(Line);
        V Direction = unit(Bow);
        if (std::abs(dot(Direction, U)) > .995)
        {
            Direction = std::abs(U.x) < .8 ? vec(1., 0., 0.) : vec(0., 0., 1.);
        }
        const V H = unit(cross(Direction, U));
        Piece((A + B) * .5, H * Width, cross(U, H) * Depth, Line * .5, Dye, Finish, Profile);
    }

    // In the pose below vec(x,y,z) is a right/forward/up offset in rig space.
    // Profile 0 is smooth, 1 tapered, 2 hooked, 3 block, 4 barrel, 5 leaf, 6 sickle.
    void Pose(double Time, double Phase, double Run, double Leap, double Climb,
              double Air, double Speed, double Charge, double Attack, double Stomp, double Clearance, Rig3& Flight)
    {
        using std::abs;
        using std::cos;
        using std::sin;
        const V Up{0.f, 0.f, 1.f};
        const V Forward{0.f, 1.f, 0.f};
        const auto Mix = [](V A, V B, double Weight) { return A + (B - A) * Weight; };
        const V Basal = vec(.055, .086, .117);
        const V HideDye = vec(.127, .228, .238);
        const V Scale = vec(.183, .31, .309);
        const V Plate = vec(.14, .366, .390);
        const V Edge = vec(.276, .492, .44);
        const V Moss = vec(.295, .49, .422);
        const V Ventral = vec(.43, .35, .248);
        const V Copper = vec(.776, .398, .151);
        const V Bone = vec(.877, .702, .436);
        const V Amber = vec(1, .476, .095);
        const V Ice = vec(.192, .912, .897);
        const V Jet = vec(.024, .042, .051);
        const double Pulse = .5 + .5 * sin(Time * 3.16);
        // Stomp starts high on the support leg, then compresses the torso
        // over the right foot. Keep the breath animation independent.
        const double LiftTime = Clamp((Stomp - .74) / .26, 0., 1.);
        const double Windup = LiftTime * LiftTime * (3. - 2. * LiftTime);
        const double Slam = (1. - Windup) * (.5 - .5 * cos(Pi * std::min(1., Stomp / .74)));
        Run *= (1. - std::min(1., Stomp * 3.));
        // In flight the crest draws power from the shoulder vents. The tail
        // steers in a travelling wave while the rear legs tuck beneath the body.
        const double LiftForce = Flight.flight;
        const double Glide = LiftForce * Flight.hoverBlend;
        const double Beat = sin(Time * 7.4);
        const double Glow = .79 * LiftForce + .22 * Beat * LiftForce + 1.195 + .24 * Pulse + 1.84 * Charge + .66 * Attack + 2.36 * Slam;
        const double Stride = sin(Phase) * Run;
        const double Lateral = cos(Phase) * Run;
        const double Shift = -.185 * Lateral + .043 * sin(Time * 2) - .59 * Windup + .36 * Slam;
        const double Bob = -.11 * cos(2 * Phase) * Run + .054 * sin(Time * 3.16) - .137 * Attack - .49 * Climb
            + .46 * Windup - .77 * Slam + .16 * Beat * LiftForce;
        const double Lean = .48 * Run + .40 * Leap + .52 * Attack + 1.34 * Climb - .33 * Windup + .87 * Slam + .25 * LiftForce - .21 * Glide;
        const V Hip = vec(Shift, -.32, 3.60 + Bob);
        const V Spine = vec(Shift * .42, .21 + Lean, 5.78 + Bob + .08 * Air - .89 * Climb);
        const V Bust = vec(Shift * .56, .57 + Lean * 1.17, 6.4 + Bob + .11 * Air - 1.09 * Climb);
        Flight.flightMount = Bust;
        const V Skull = vec(Shift * .79, 1.62 + Lean * 1.54,
            8.56 + Bob - .38 * Lean + .215 * Air + .12 * Charge - 1.73 * Climb);
        const double HeadYaw = .089 * sin(Time * 1.74) * (1 - Run) + .064 * Stride;
        const double HeadPitch = .031 * sin(Time * 3.15) + .21 * Attack + .088 * Charge + .065 * Air
            + .17 * Windup - .26 * Slam;
        const auto Head = [&](double X, double Y, double Z)
        {
            const double D = Y * cos(HeadPitch) - Z * sin(HeadPitch);
            return Skull + vec(X * cos(HeadYaw) - D * sin(HeadYaw), X * sin(HeadYaw) + D * cos(HeadYaw),
                Y * sin(HeadPitch) + Z * cos(HeadPitch));
        };

        // Weight-bearing pelvis, stacked thoracic armour and overlapping belly scutes.
        Oval(Hip, 1.63, 1.49, 1.48, HideDye, .56, -.206);
        Form(Hip + vec(0, -.12, -.77), Bust + vec(0, .04, 1), 1.67, 1.5, HideDye, 0, .54);
        Oval(Spine, 1.828, 1.56, 1.623, Scale, .48, .34);
        Oval(Bust, 1.93, 1.365, 1.247, HideDye, .49, .22);
        Form(Bust + vec(0, -.14, -.83), Skull + vec(0, .20, .29), 1.365, 1.27, Plate, 4, .54);
        for (int J = 0; J < 7; ++J)
        {
            const double U = J / 6.;
            V Q = Mix(Hip, Skull, U * .936);
            Q.y += 1.094 + .168 * sin(U * Pi) + .106 * Lean;
            Oval(Q, 1.135 - .34 * U, .347, .579, Ventral, .57, -.355, 0, 3);
        }

        // Keep the cosmetic rudder clear of the previous floor on a climbing
        // transition. A short rear ray bends its tip, independent of camera motion.
        BendRadius = Clamp(Clearance - 1.76, 1.5, 3.35);
        BendStart = Max(.55, Clearance - .94 - BendRadius);
        const double Freedom = Clamp((Clearance - 3.4) / 9.7, .04, 1);
        const auto Tail = [&](double U)
        {
            return vec(
                Shift * (1 - U) + Freedom * U * (
                    1.63 * sin(Time * 1.7 - 3.4 * U) + Run * 1.37 * sin(Phase - U * 3.0) + .87 + Attack * 2.24 * U),
                -.64 - 9.21 * U + .54 * Run * U * U,
                3.55 + Bob * (1 - U) - 2.49 * sin(2.20 * U) + .30 * U * sin(Time * 2.56 - U * 2)
                    + U * (.59 * Leap + .33 * Run + 1.84 * Slam + LiftForce * (.58 + .53 * sin(Time * 5.1 - 6. * U))) + .95 * Attack * U * U);
        };
        for (int J = 0; J < 12; ++J)
        {
            const double U = J / 12.;
            const V A = Tail(U - .021);
            const V B = Tail(U + .105);
            const double S = 1 - U;
            const double D = .173 + 1.188 * S * S;
            Form(A, B, D, D * .948, J % 3 == 2 ? Scale : HideDye, 4, .48, Up);
            const V Q = Tail(U + .026);
            Form(Q + vec(0, .44, D * .65), Q + vec(0, -.766, D + .96 * S + .24),
                .222 * S + .097, .405 * S + .087, Scale, 2, .415);
            if (J % 3 == 1)
            {
                Form(Q + vec(0, .154, D * .921), Q + vec(0, -.695, D + .88 * S + .21), .064, .19 * S + .067, Ice, 5, Glow - .064);
            }
            if (J < 9)
            {
                for (const double Side : {-1., 1.})
                {
                    Form(Q + vec(Side * D * .652, .44, D * .28), Q + vec(Side * D * 1.127, -.577, D * .73),
                        D * .334, D * .223, J % 3 == 1 ? Plate : Scale, 1, .37, vec(Side, 0, 1));
                }
            }
        }
        for (const double Side : {-1., 1.})
        {
            const V A = Tail(.849);
            const V B = Tail(1) + vec(Side * .712, -1.095, .815);
            Form(A, B, .248, .333, Plate, 6, .37, vec(Side, 0, .25));
            Form(A + vec(Side * .294, .046, .348), B + vec(0, 0, .035), .085, .168, Ice, 5, Glow, vec(Side, 0, 0));
        }
        BendStart = 1.e10;

        // Hinged haunches, digitigrade ankles, contra-lateral shoulders and forearms.
        for (const double Side : {-1., 1.})
        {
            // One gait cycle advances 11 + 0.02 * Speed millimetres.
            // During stance, move the planted foot backwards by that exact distance.
            // Round off the turning points, then lift smoothly through the return arc.
            const double D = std::fmod(Phase + (Side < 0 ? Pi : 0), Tau) - Pi;
            const double Off = Max(0, abs(D) - .93);
            const double Gait = Off / (Pi - .93);
            const double StepRadius = (11. + Speed * .02) / Tau;
            const double Recovery = (.93 + .18 * (1 - std::exp(-Off / .18))) * cos(Pi * .5 * Gait);
            const double Reach = -(Off > 0 ? (D < 0 ? -1. : 1.) * Recovery : D) * StepRadius * Run
                + (Side > 0 ? 1.12 * Windup + .57 * Slam : 0.);
            const double Swing = Side * Stride;
            const double Lift = (.5 - .5 * cos(Pi * Gait)) * Run + (Side > 0 ? 1.63 * Windup : 0.);
            const V Thigh = Hip + vec(1.268 * Side, -.06, .19);
            const V Knee = vec(Shift + Side * 1.91, 1.08 + 1.21 * Swing + Side * .225 * (1 - Run) + .43 * Lift + .61 * Leap,
                2.40 + .66 * Lift + Bob * .7 + .48 * Leap);
            const V Heel = vec(Side * 1.721, -1.26 + .87 * Reach + Side * .339 * (1 - Run) - .78 * Leap - .7 * LiftForce,
                1.39 + 1.04 * Lift + .64 * Leap);
            const V Ankle = vec(Side * (1.72 + .16 * Lift), -.395 + Reach + Side * .415 * (1 - Run) - 1.03 * Leap - .88 * LiftForce,
                .375 + 1.21 * Lift + Leap * (.84 + Side * .3) + LiftForce * (.17 + .11 * Side * Beat));
            Form(Thigh + vec(0, -.69, .91), Knee + vec(0, .4, -.58), 1.19, 1.187, HideDye, 0, .58);
            Oval(Thigh + vec(Side * .095, .02, -.07), 1.03, 1.325, 1.32, HideDye, .53, .088);
            Form(Thigh + vec(Side * .57, -.84, .68), Knee + vec(Side * .42, .23, -.53), .714, .649, Plate, 5, .39, vec(Side, 0, 0));
            for (int J = 0; J < 3; ++J)
            {
                const V Q = Thigh + vec(Side * (.48 + .102 * J), -.83 - .049 * J, .56 - J * .51);
                Form(Q + vec(Side * .28, .40, .21), Q + vec(Side * .13, -.61, -.33), .427,
                    .302, J == 0 ? Edge : Plate, 5, .41, vec(Side, -.82, .14));
            }
            Oval(Knee, .687, .74, .72, Plate, .42, .134, 0, 3);
            Form(Knee + vec(0, .45, .17), Heel + vec(0, -.35, -.187), .74, .752, HideDye, 5, .48);
            Oval(Heel, .528, .652, .574, Scale, .44);
            Form(Heel + vec(Side * .021, .13, -.215), Heel + vec(Side * .26, -.95, .5), .204, .203, Copper, 2, .43, Up);
            Form(Heel + vec(0, -.22, .34), Ankle + vec(0, .19, -.21), .493, .512, Plate, 4, .485);
            Oval(Ankle + vec(0, .355, 0), .729, .992, .361, HideDye, .56, -.043, -Side * .138, 3);
            for (int J = -1; J <= 1; ++J)
            {
                const V Knuckle = Ankle + vec(Side * .19 + J * .48, 1.05 - abs(J) * .131, -.111);
                const V Nail = Knuckle + vec(Side * .11 + J * .24, 1.132 - .159 * abs(J), -.241);
                Oval(Knuckle, .312, .597, .249, Scale, .49, -.063, -Side * .15 - J * .18);
                beast.feet[toe++] = beast.root + WorldVector(Knuckle + vec(0, .053, -.249));
                Form(Knuckle + vec(0, .18, .041), Nail, .2, .185, Bone, 2, .365, Up);
            }
            const V Shoulder = Bust + vec(Side * 1.756, -.08 - Side * .29 * Stride, -.065);
            const V Elbow = Shoulder + vec(Side * (.901 + .541 * Leap + .69 * Stomp + .52 * LiftForce), -.42 - .86 * Swing + .74 * Attack + Climb,
                -1.386 + .44 * Leap + LiftForce * (.51 + .17 * Beat) + .27 * Attack - .557 * Climb + 1.41 * Windup + .73 * Slam);
            V Wrist = Elbow + vec(Side * (.061 + .392 * Leap + .42 * LiftForce), 1.39 - .53 * Swing + .65 * Attack,
                -1.03 - .284 * Swing + .697 * Attack + 1.03 * Windup);

            // The foreclaws make alternating contact with walls during grip.
            Wrist.z += (1.617 + 1.19 * Max(0, -Side * Lateral) + Attack - Wrist.z) * Climb;
            const V Palm = Wrist + vec(Side * .028, .08, -.402);
            Oval(Shoulder, .945, 1.064, 1.002, HideDye, .48);
            Form(Shoulder + vec(Side * .22, .24, .87), Shoulder + vec(Side * 1.12,
                -.9, -.47), .73, .685, Plate, 5, .358, vec(Side, 0, .41));
            Form(Shoulder + vec(Side * .466, .18, .896), Shoulder + vec(Side * 1.132,
                -.68, .293), .156, .181, Copper, 5, .332, vec(Side, 0, .83));
            Form(Shoulder + vec(Side * .744, .108, .704), Shoulder + vec(Side * 1.36,
                -1.106, .265), .34, .248, Edge, 2, .44, vec(Side, 0, .83));
            const V Clavicle = Bust + vec(Side * .468, 1.168, .664);
            Form(Clavicle, Shoulder + vec(-Side * .163, 1.111, -.6), .494, .397, Scale, 5, .49, vec(Side, 1, 0));
            Form(Clavicle + vec(0, .19, -.039), Shoulder + vec(-Side * .49, 1.307, -.074), .096, .14, Copper, 2, .416, Forward);
            Form(Shoulder + vec(-Side * .45, .035, .7), Elbow + vec(Side * .23, -.14, -.33), .739, .731, Scale, 0, .51);
            Oval(Elbow, .522, .57, .531, HideDye, .58);
            Form(Elbow + vec(0, -.42, .26), Wrist + vec(0, .487, -.263), .634, .705, Plate, 5, .417, vec(Side, 0, 0));
            for (int J = 0; J < 2; ++J)
            {
                const V Q = Mix(Elbow, Wrist, J * .38);
                Form(Q + vec(Side * .244, .12, -.06), Q + vec(Side * (.764 - J * .15),
                    -.769 + J * .16, .52), .212, .276, J == 0 ? Edge : Scale, 2, .377, Up);
            }
            Oval(Palm, .493, .531, .574, HideDye, .546);
            for (int J = -1; J <= 1; ++J)
            {
                const V Toe = Palm + vec(Side * .257, J * .309, -.248);
                Oval(Toe, .257, .245, .337, Scale, .505);
                Form(Toe, Toe + vec(-Side * .271, J * .117, -.885 + .099 * abs(J)), .165, .187, Bone, 6, .362, vec(Side, .04, 0));
            }

            // Back plates radiate into overlapping curved ribs, lifted when charging.
            for (int J = 0; J < 6; ++J)
            {
                const double U = J / 5.;
                const double Wide = sin(Pi * U);
                V Q = Mix(Hip, Skull, U * .85);
                Q.y -= 1.266 + .32 * Wide;
                const V Start = Q + vec(Side * (.84 + .296 * Wide), .513, -.274);
                const V End = Q + vec(Side * .069, -.645, .312 + .141 * Wide);
                Form(Start, End, .464, .324, J % 2 == 0 ? Edge : Plate, 5, .442, vec(Side * .09, -1, -.15));
                Form(Q + vec(Side * .92, -.18, .261), End + vec(Side * .098, -.034, .119), .12, .121,
                    J % 2 == 0 ? Ice : Moss, 5, J % 2 == 0 ? Glow : .44, vec(0, -1, 0));
                const V Point = Q + vec(Side * (1.115 + .451 * Wide + Charge * .202),
                    -.847 - .49 * Wide, .531 + .44 * Wide + Charge * .15);
                Form(Q + vec(Side * .741, .151, -.14), Point, .216, .426, HideDye, 2, .41, vec(Side * .5, .141, .757));
                if (J % 2 == 1)
                {
                    Form(Q + vec(Side * .898, -.236, .319), Point, .078, .125, Copper, 1, .382, vec(Side, 0, 0));
                }
            }
        }

        // Broad predatory skull, articulated mandible and contrasting throat.
        Oval(Skull, 1.512, 1.58, 1.267, HideDye, .49, HeadPitch, HeadYaw, 3);
        Oval(Head(0, .825, .21), 1.464, 1.304, 1.063, Scale, .432, HeadPitch, HeadYaw, 3);
        Oval(Head(0, 1.783, .041), 1.035, 1.214, .593, Plate, .432, -.095 + HeadPitch, HeadYaw, 3);
        Oval(Head(0, 1.564, -.434 - .226 * Attack), 1.087, 1.323, .154 + .281 * Attack,
            Jet, .47, -.197 * Attack + HeadPitch, HeadYaw, 3);
        Oval(Head(0, 1.535, -.757 - .533 * Attack), 1.016, 1.334, .311, Ventral, .546, -.25 * Attack + HeadPitch, HeadYaw, 3);

        // Retract the charged throat into the jaw at rest to retain identical topology.
        const double Heat = Attack > .03 || Charge > .08 ? Max(.066, Max(Attack, .64 * Charge)) : 0.;
        const double Size = Max(.05, Heat);
        Oval(Head(0, Heat > 0 ? 2.89 : 1.95, -.534 - .237 * Attack), .706 * Size, .128, .296 * Size,
            Ice, Heat > 0 ? 1.353 + Heat * 3.6 : .43, HeadPitch, HeadYaw);

        // Small broken ridges around the crown and neck break up the round cranium.
        for (int J = 0; J < 3; ++J)
        {
            const V B = Head(0, -.31 - .44 * J, 1.094 - .225 * J);
            Form(B, B + vec(0, -1.361, .625 - .195 * J), .333, .352, J == 1 ? Scale : Plate, 2, .424, Up);
        }
        for (const double Side : {-1., 1.})
        {
            for (int J = 0; J < 3; ++J)
            {
                const V B = Head(Side * (.651 + .157 * J), -.609 - .193 * J, .991 - .28 * J);
                Form(B, B + vec(Side * .125, -1.12, .449 - .295 * J), .332, .315, J == 0 ? Edge : Scale, 5, .48, Up);
            }
            Form(Head(Side * .819, .66, -.62), Head(Side * .92, 2.299, -.582), .398, .364, Plate, 5, .46, vec(Side, 0, 0));
            for (int J = 0; J < 4; ++J)
            {
                const V A = Head(Side * (1.132 - .053 * J), 1.65 + .329 * J, -.315);
                Form(A, A + vec(-Side * .03, .027, -.305 - .126 * (J == 2)), .076, .098, Bone, 1, .364);
            }
            const V Fang = Head(Side * .687, 2.811, -.319);
            Form(Fang, Fang + vec(-Side * .069, .098, -.444), .119, .115, Bone, 2, .383, Forward);
            Oval(Head(Side * .651, 2.777, .246), .132, .195, .131, Jet, .387, -.6 + HeadPitch, HeadYaw - Side * .31);
            // The eyelid narrows over a stationary brow.
            const double EyePhase = std::fmod(Time + 2.11 + .41 * sin(.94 * Time), 4.63);
            const double EyeOpen = 1. - .92 * std::exp(-230. * (EyePhase - .15) * (EyePhase - .15));
            const V Eye = Head(Side * 1.25, 1.36, .376);
            Oval(Eye, .337, .533, .367, Basal, .331, .28 + HeadPitch, HeadYaw + Side * .603);
            Oval(Head(Side * 1.427, 1.503, .386), .241, .405, .213 * EyeOpen, Amber, 2.14, .185 + HeadPitch, HeadYaw + Side * .736);
            Oval(Head(Side * 1.566, 1.684, .355), .089, .071, .175 * EyeOpen, Jet, .163, .07 + HeadPitch, HeadYaw + Side * .621);
            Form(Head(Side * .873, 2.01, .475), Head(Side * 1.988, .016, 1.58), .378, .367, Plate, 5, .37, Up);
            Form(Head(Side * .842, 1.814, .654), Head(Side * 1.434, .066, 1.555), .125, .155, Copper, 1, .38, Up);

            // Twin sickle crests are separate from the revolving lower gill fans.
            const V Plane = vec(Side, 0, 0);
            const V Tip = Head(Side * (1.222 + .26 * Charge), -2.28, 2.76 + .12 * Charge);
            Form(Head(Side * 1.015, .41, .319), Tip, .456, .62, Plate, 6, .364, Plane);
            Form(Head(Side * 1.762, -.253, .559), Tip + vec(Side * .022, .022, 0), .191, .497, Ice, 6, Glow, Plane);
            Form(Head(Side * 1.47, -.358, .642), Tip + vec(Side * .039, -.036, -.123), .291, .41, HideDye, 6, .431, Plane);
            for (int J = 0; J < 3; ++J)
            {
                const V Start = Head(1.136 * Side, .475, -.373 + .293 * J);
                const V End = Head(Side * (2.126 + J * .22 + .36 * Charge),
                    -1.364 - .115 * J, -.716 + .842 * J + .24 * Attack);
                Form(Start, End, .36, .364, J == 1 ? Edge : Scale, 2, .393, vec(Side, .12, .08));
                Form(Start + vec(Side * .368, -.15, .082), End + vec(0, -.013, 0), .145, .298,
                    J == 1 ? Ice : Copper, 2, J == 1 ? Glow : .374, vec(Side, 0, 0));
            }
            for (int J = 0; J < 3; ++J)
            {
                const V Q = Head(Side * (.576 + .207 * J), -1.501 + .047 * J, .578 - .389 * J);
                Oval(Q, .117, .168, .119, Ice, Glow);
            }
        }
    }
};
} // namespace

void Beast::update(Pose pose, float dt, float clearance, float verticalVelocity) {
    const auto bounded = [](float x, float low, float high, float fallback) {
        return std::isfinite(x) ? clamp(x, low, high) : fallback;
    };
    const float scale = bounded(size, .5f, 2.f, 1.f);
    const float contact = bounded(radius, .001f, .009f, .00345f * scale);
    const int id = model >= 0 && model < int(std::size(roster)) ? model : 0;
    dt = bounded(dt, 0.f, 1.f, 0.f);
    if (!std::isfinite(dot(pose.center,pose.center))) pose.center = {};
    if (!std::isfinite(dot(pose.up,pose.up))) pose.up = {};
    if (!std::isfinite(dot(pose.facing,pose.facing))) pose.facing = {};
    up = unit(pose.up, {0, 0, 1});
    const V tangent = std::abs(up.y) < .9f ? V{0, 1, 0} : V{1, 0, 0};
    right = unit(cross(pose.facing, up), unit(cross(tangent, up)));
    forward = unit(cross(up, right));
    const double speed = bounded(pose.speed / scale * 1000.f, 0.f, 345.f, 0.f);
    const double target = pose.grounded ? Clamp(speed / 55., 0., 1.) : 0.;
    age += dt;
    stance += (target - stance) * (1. - std::exp(-35. * dt));
    if (pose.grounded) {
        phase = std::fmod(phase + Tau * speed * dt / (11. + speed * .02), Tau);
    }
    const float climb = pose.grounded ? clamp(1.f - up.z, 0.f, 1.f) : 0.f;
    const float air = pose.grounded ? 0.f : 1.f;
    const float walk = pose.grounded ? float(stance) : 0.f;
    const float charge = bounded(pose.charge, 0.f, 1.f, 0.f);
    const float attack = bounded(pose.attack, 0.f, 1.f, 0.f);
    const float primary = secondary ? 0.f : attack;
    const float alt = secondary ? attack : 0.f;
    const float rear = bounded(clearance * 1000.f, 0.f, 16.f, 16.f);

    // Build at the origin so tiny local joints keep their full precision.
    // Unused toe slots stay high above the shadow plane, even after a switch.
    root = {};
    for (V& foot : feet) foot = up * .012f;
    parts.clear();
    parts.reserve(320);
    Rig3 rig{*this, float(age), float(phase), walk, air, climb, charge, primary, alt,
             rear, roster[id].accent};
    rig.flight = bounded(flight, 0.f, 1.f, 0.f);
    rig.hover = hover;
    hoverBlend += ((hover ? 1.f : 0.f) - hoverBlend) * (1.f - std::exp(-16.f * dt));
    rig.hoverBlend = hoverBlend;
    if (id == 0) {
        Rig kaiju{*this};
        const float rise = air * bounded(verticalVelocity / .18f, -1.f, 1.f, 0.f);
        kaiju.Pose(age, phase, walk, air, climb, rise, speed, charge, primary, alt, rear, rig);
        assert(kaiju.toe == 6 && parts.size() == 239);
    } else {
        switch (id) {
            case 1: case 3: case 5: mechs(rig, id); break;
            case 2: case 4: wilds(rig, id); break;
            case 6: case 8: case 9: arcane(rig, id); break;
            default:
                if (id < 21) forgeHero(rig,id);
                else visitorHero(rig,id);
                break;
        }
        assert(!parts.empty());
    }
    if (id < 10 && id != 7 && rig.flight > .005f) propulsion(rig, id);
    root = pose.center - up * contact;
    for (Instance& part : parts) {
        part.center = root + part.center * scale;
        part.ax *= scale;
        part.ay *= scale;
        part.az *= scale;
    }
    for (V& foot : feet) foot = root + foot * scale;
}
