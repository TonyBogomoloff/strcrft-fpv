# Combat presentation

Rifle shots kick the camera upward and displace the weapon, which returns smoothly.
Point damage emits short-lived purple blood droplets at the impact point and applies
an additive mesh flinch. Existing attack clips drive attack windups: zergling damage
is delayed 0.22 seconds, ultralisk damage 0.4 seconds, and hydralisk projectiles 0.3
seconds. Impact checks re-evaluate range and cover; movement and dodging still matter.

Hydralisks fire green emissive acid with a droplet trail and contact splash. Firebats
emit two expanding, rising, noise-eroded additive flame jets; particles stop at static
cover. Cone damage retains its existing occlusion and rate controls.

Zerg and firebat bodies remain until the level ends. Death disables collision and AI;
settled bodies stop ticking. Dead units do not count toward active-enemy limits,
including the ultralisk limit, and cannot award repeated kills. Airborne zerg deaths
settle to terrain. The available unit assets have no death clips; the current fall
is procedural, not an imported skeletal death animation or physics ragdoll.

## Build and verification

`Scripts/build.sh` creates the flame material before cooking. Original licensed SC2
assets remain outside Git. Targeted runtime regression checks extend the existing
`-SCPOVSmokeChecks -SCPOVNoEnemies -SCPOVAutoExtract -SCPOVTestDuration=12` scenario:
corpses must retain zero health, disable collision, reject repeated kill credit and
remain present with ticking disabled after eight seconds.

`-SCPOVCaptureTour -SCPOVCombatCapture -SCPOVNoEnemies` renders a short staged battle
and saves `combat_flames.png`, `combat_acid.png`, and `combat_corpses.png` under Saved/
Screenshots. This diagnostic scenario is disabled by default and excluded in Shipping.
