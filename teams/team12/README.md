# team12 · Football Stadium

Amirabbas Entezari (40231006) and Mahan Zavari (40231027) are building a football stadium on CityLab's double plot SP-1 + SP-2 (160 × 100 m). The red-and-white Allianz Arena-inspired shell wraps an open pitch and two seating tiers. The street entrance has a شهر فرش billboard on the left and ticket windows on the right. From there, a paved approach leads to the spectator portal. A football monument marks the plaza. The east side has a walk-in fan shop with three jersey designs, a scarf, caps and a display ball, plus a parking lot with 12 marked spaces.

## Setup

Install Visual Studio Community with Desktop development with C++, the Windows SDK and CMake tools, and Python 3.8 or newer. From the repository root, run:

```powershell
python tools/citylab.py doctor
python tools/citylab.py run team12
python tools/citylab.py lint team12
python tools/citylab.py check team12
```

If PowerShell cannot resolve `python`, use `py`, `python3`, or the full path to your installed Python. With uv, use `uv python list --only-installed` to locate the executable. The [root setup guide](../../README.md#setup-method-1-visual-studio-windows-recommended) covers fresh installations.

The checker writes a JSON report and four screenshots under `build/check/`.

## Phase 1 report

This section records the Phase 1 submission. The Phase 2 section below records the later work on the fourth structure, terrain, and pivots.

The [Phase 1 handout](../../docs/phases/phase1-build-the-plot.pdf) defines the requirements below. The [architecture note](ARCHITECTURE.md) records dimensions, paths and implementation checkpoints. The latest CityLab check passed with 90,545 of 100,000 vertices, an open 10 m gate, and zero failures or warnings. The lint check also passed.

![Labeled plot plan showing the stadium, gate, ticket booth, billboard, monument, fan shop, and 12-space parking lot](report/plot-plan.png)

| Phase 1 minimum | Current scene | Implementation |
| --- | --- | --- |
| Ground and paths | Ground covers 160 × 100 m. Paved routes reach the stadium, booth, fan shop and parking lot. The 20 × 20 m empty-area limit still needs verification. | [`drawLandscape`](src/Landscape.cpp), [`makeStadiumLayout`](src/StadiumLayout.cpp) |
| Four main structures with at least eight components each, one taller than 8 m or with two storeys | Three buildings are modeled. The 24 m stadium has more than eight components. The booth has 26 pieces, and the fan shop includes walls, roof, fascia, display bays, merchandise and an interior counter. A fourth main structure remains outstanding. | [`StadiumZone::draw`](src/MyZone.cpp), [`drawTicketOffice` and `drawFanShop`](src/Facilities.cpp) |
| Street-visible landmark at least 4 m tall, with at least five components | The football sits at a center height of 4.21 m above the plot on a five-piece plinth. | [`drawMonument`](src/Landscape.cpp) |
| Translation, rotation and scaling, including at least three nonuniformly scaled parts and a non-Y rotation | Roof supports use separate width, height and length scale factors on every beam. The entrance canopy rotates about X and the football rotates about Z. | [`drawStadiumRoof`](src/Roof.cpp), [`drawMonument`](src/Landscape.cpp) |
| Two rotations about off-center pivots | One implemented. The entrance canopy tilts 12° about its hinge at stadium-local (0, 4.8, 37.6) m. | [`drawStadiumRoof`](src/Roof.cpp) |
| Three reusable models with at least five placements each | 24 trees, 11 lamps, five benches and eight bollards share their respective models. `drawObjects` applies placement, yaw and scale from the layout data. | [`makeGrounds` and `drawObjects`](src/Landscape.cpp) |
| Two closed hand-built meshes, one with at least ten faces | The football has 32 polygon panels, and each façade cushion has 12 polygon faces. Both are triangulated for drawing. | [`buildFootball`](src/Landscape.cpp), [`addCushion`](src/Architecture.cpp) |
| Three nested frames and at least 12 leaf components | Stadium → section → row → seat. The eight sections share 3,116 seat leaves. | [`StadiumZone::draw`](src/MyZone.cpp), [`drawSeatingBowl`](src/SeatingBowl.cpp) |

### Math in code

The football in [`drawMonument`](src/Landscape.cpp) uses the following model matrix for the assigned plot. OpenGL post-multiplies the current matrix, so a column vertex passes through the rightmost operation first.

```text
M = T(15, 0.02, 40) · S(1, 1, 1) · T(0, 4.19, 0) · Rz(18°) · S(0.75, 0.75, 0.75)
```

The inner scale sets the ball size, the Z rotation tilts its panels, and the inner translation raises the ball above the plinth. The outer scale adapts the monument's width and depth to the plot and equals the identity on SP-1 + SP-2. The outer translation places the monument beside the entrance.

Let φ = (1 + √5) / 2. In [`buildFootball`](src/Landscape.cpp), truncating one third of the way from (0, −1, φ) to (0, 1, φ) gives the panel vertex **v = (0, −1/3, φ, 1)**. Applying the five factors from right to left gives the following coordinates in metres.

| Operation | Position (x, y, z) |
| --- | --- |
| Scale by 0.75 | (0, −0.250000, 1.213525) |
| Rotate 18° about Z | (0.25 sin 18°, −0.25 cos 18°, 1.213525) = (0.077254, −0.237764, 1.213525) |
| Raise by 4.19 m | (0.077254, 3.952236, 1.213525) |
| Apply the unit monument scale | (0.077254, 3.952236, 1.213525) |
| Translate to plot coordinates | **(15.077254, 3.972236, 41.213525)** |

The experiment draws a pink sphere of radius 0.075 m at that plot coordinate in both captures. In the first capture it sits on the calculated panel corner. In the second, swapping the calls to `glTranslatef(0, 4.19, 0)` and `glRotatef(18, 0, 0, 1)` rotates the upward displacement as well, moving the vertex to **(13.782473, 3.767163, 41.213525)**. The sphere stays fixed at the original position. Both captures use the same camera. The two variants were built in a temporary copy for the report.

| Original order, T · R | Swapped order, R · T |
| --- | --- |
| ![Pink sphere on the computed football panel corner](report/transform-original.png) | ![Football shifted left of its original plot-local marker](report/transform-swapped.png) |

### Coordinate frames

```text
Plot
└── Stadium   T(stadiumCenter) · Ry(stadiumYawDegrees)
    └── Section   T(section.origin)
        └── Row   T(row.origin), relative to the section
            └── Seat   T(seat.position) · Ry(seat.yawDegrees), relative to the row
```

Each seat inherits the stadium, section and row transforms. The stadium transform in [`MyZone.cpp`](src/MyZone.cpp) also parents the roof, façade and pitch, so changing that drawing transform carries the whole stadium with it. [`drawSeatingBowl`](src/SeatingBowl.cpp) applies the three local seating frames and restores each parent frame on exit.

### Scene screenshots

| Gate at visitor eye height | Aerial overview | Football monument |
| --- | --- | --- |
| ![View from the street into the gate, with the billboard on the left and the ticket booth on the right](report/gate.png) | ![Aerial view of the stadium, plaza and paved approaches](report/aerial.png) | ![Close view of the football and its plinth](report/landmark.png) |

![Street-facing شهر فرش billboard on two steel posts](report/billboard.png)

| Fan shop | Parking lot |
| --- | --- |
| ![Fan shop with an open entry between jersey and merchandise displays](report/fan-shop.png) | ![Overhead view of the 12 marked stalls and central aisle](report/parking.png) |

The scene and experiment images use CityLab's screenshot command with fixed camera poses. In the interactive viewer, **F12** saves the current view.

## Review benchmarks

The roof uses 48 angular slices in its closed profile. The bowl uses fewer tread slices while retaining all 3,116 seat placements, aisle and tunnel cuts, and the original stair meshes. The façade cushions retain their original front facets and use a flat rear cap. The backing is one closed ring. Tree crowns use six slices, and the roof lettering combines adjacent painted cells.

| Release build | Checker vertices | Headroom | Mean draw time | Range of run averages |
|---|---:|---:|---:|---:|
| Before review fixes | 97,676 | 2,324 | 0.643 ms | 0.624–0.657 ms |
| Geometry changes with immediate rendering | 87,644 | 12,356 | 0.576 ms | 0.570–0.588 ms |
| Geometry changes with display lists | 87,644 | 12,356 | 0.320 ms | 0.002–0.559 ms |

Each row uses three CityLab checker runs on the same Windows MSVC/Ninja Release build configuration and RTX 3060 Laptop GPU. CityLab measures CPU time in `draw()`. Mean CPU draw time fell by about 50% from the local baseline, with substantial run-to-run variation after caching. All nine runs passed the 6 ms performance threshold. The course review measured 16.63 ms on its own setup. Geometry changes saved 10,032 vertices (10.3%). The review's proposed 85,000-vertex target remains 2,644 vertices away.

[`StadiumZone::init`](src/MyZone.cpp) compiles the static grounds, façade, roof, signs, bowl, interior decorations and pitch. [`DisplayList`](src/Geometry.h) calls each list under the same modelview transforms as immediate rendering and falls back to direct drawing if allocation fails. The dynamic materials and lights are applied at draw time in [`Architecture.cpp`](src/Architecture.cpp), [`Roof.cpp`](src/Roof.cpp) and [`MyZone.cpp`](src/MyZone.cpp). CityLab's feedback checker counts 87,644 vertices with either rendering path.

For future work, use a `team12` branch on the fork following the [course workflow](../../docs/workflow.md#once-per-team).

## Phase 2 · Allianz Arena Matchday

Ahead of kickoff, the broadcast rig sweeps the sideline, the cable camera tracks the pitch, and four entrance flags show the wind. The service cart runs its route behind the parking stalls. On the pitch, a demonstration shot strikes the goal net and briefly widens the plaza fountain spray. The Stadium Operations Center adds a fourth main structure with a paved public approach and keeps the original 12 parking spaces.

### Requirements

| Handout minimum | Scene and implementation |
| --- | --- |
| Eight moving elements in at least three areas, with one visible from the gate | Nine moving geometric elements and one particle system span the plaza, parking service lane and stadium. The flags face the street. See the element list below. |
| Three nested frames and at least two simultaneously moving joints, each with a 30° range or 1 m travel | Four camera-crane frames with simultaneous 44°, 40° and 54° joint sweeps. [`BroadcastCamera::draw`](src/BroadcastCamera.cpp) |
| Two eased movements at least one second long, one keyed and one timed, including a 45° off-center rotation | The keyed shutter travels 70° and the timed barrier travels 85°, both on two-second transitions. [`AnimatedFacilities::update`](src/AnimatedFacilities.cpp) |
| Three or more cubic Bézier segments, length at least 30 m, C¹ at each join, tangent alignment and a debug key | Six closed cubic segments totaling 122.133 m, a carrier aligned to the analytic derivative, and curve and control polygons on `p`. [`BezierPath::build`](src/BezierPath.cpp) and [`Spidercam::draw`](src/Spidercam.cpp) |
| At least 100 simultaneous particles with Euler integration, gravity and another acceleration, random emission and age-dependent visuals | 160 continuously recycled droplets receive gravity and wind. Direction, speed and lifetime vary, and each droplet changes size and color as it ages. [`ParticleFountain`](src/Particles.cpp) |
| Phase 1 integration, reset, code structure and CityLab compatibility | The fourth building, finished tunnel and fixed service-door pivot supplement the original stadium. F8 resets queued controls, moving poses, timers, fountain seed and debug display. [`StadiumZone`](src/MyZone.cpp) owns the lifecycle. |

### Moving elements

| Element | Area and purpose | Motion and trigger |
| --- | --- | --- |
| Broadcast crane | Stadium sideline, operator framing | Nested yaw, boom lift and head pan. Runs continuously and the camera follows the boom's arc. |
| Spidercam | Pitch overhead, tracking the ball | The carrier runs continuously along a closed cubic route at approximately 2 m/s. Its gimbal aims at the ball through the passes, shot and return. `p` toggles the curve overlay. |
| Ticket window shutter | Gate plaza, serving spectators | `t` eases between 0° and 70° about the hinge. Repeated presses reverse from the current angle. |
| Parking barrier | Service lane, holding cart traffic | Timed 85° hinge swing. It opens in anticipation of the cart and closes after clearance. |
| Maintenance cart | Operations Center, moving equipment | Scheduled service run or `m`. The cart eases into motion and rolls its wheels by signed travel distance divided by wheel radius. |
| Entrance flags | Plaza frontage, showing wind | Four periodic cloth waves with a 2.45 s period and quarter-cycle phase offsets. The pole edge stays fixed. |
| Turnstile | Side entrance, single admission | `g` advances the rotor 120° using four file-driven angle keys. |
| Ball | Pitch, demonstrating a buildup and shot | Automatic play alternates Bayern and Barcelona. The ball rolls through two eased zigzag passes in 1.35 s and 1.65 s, takes a 1.2 s shot on an arc, then returns to midfield over 6.5 s after settling. The pass positions vary between attacks. |
| Goal net | Pitch, following the ball's impact | The central net deflects after contact while its supports stay fixed. |
| Fountain | Plaza, matchday decoration | Gravity and wind move 160 droplets. The spray widens briefly after a goal. |

Keys are active near the plot. F8 resets all motion, F3 toggles CityLab statistics, and F12 saves the viewer's current frame.

### Crane coordinate frames

`t` is zone time in seconds and all angles below are in degrees. The offsets are measured on the assigned plot.

```text
Stadium
└── Base                  T(origin) · S(plot scale)
    └── Turret            Ry(22 sin(2πt/13))
        └── Boom          T(0, 1.26, 0) · Rz(23 + 20 sin(2πt/9 + 0.44))
            └── Camera    T(4.35, 0, 0) · Ry(84 + 27 sin(2πt/6.5 + 0.83)) · Rz(-16)
```

The yaw, lift and head pan animate simultaneously. Each matrix is local to its parent, so moving the base carries the complete sweep. The translations put the boom pivot at the turret hinge and the camera pivot at the boom tip.

### Easing

For the shutter and barrier, set `u = clamp((t − start) / duration, 0, 1)` and interpolate the angle as `a + (b − a)E(u)` with `E(u) = 3u² − 2u³`. Its derivative `6u − 6u²` vanishes at both endpoints, giving zero angular speed at the start and end. When the ticket key arrives mid-motion, the current angle becomes the new `a`. The angle is continuous across that reversal. The parking sequence uses the same easing to lift the arm before the cart crosses.

The turnstile reads [`turnstile-keyframes.txt`](assets/turnstile-keyframes.txt) through `ctx.assetPath()` in `init()`. It eases between the four time-angle pairs. Edit the asset and relaunch CityLab to change the timing without recompiling.

### Spidercam path and midpoint

Waypoints A through F are `(-26,12,0)`, `(-14,12,-10)`, `(14,12,-10)`, `(26,12,0)`, `(14,12,10)` and `(-14,12,10)` in stadium metres. Indices wrap around the closed loop. For segment `i` use `B₀=Pᵢ`, `B₁=Pᵢ+(Pᵢ₊₁−Pᵢ₋₁)/6`, `B₂=Pᵢ₊₁−(Pᵢ₊₂−Pᵢ)/6`, and `B₃=Pᵢ₊₁`. These are the cubic Bézier controls obtained from the uniform Catmull–Rom endpoint tangents.

The following control polygons list `(x,z)`, with every control at `y=12`.

| Segment | B₀ | B₁ | B₂ | B₃ |
| --- | --- | --- | --- | --- |
| AB | (−26, 0) | (−26, −10/3) | (−62/3, −25/3) | (−14, −10) |
| BC | (−14, −10) | (−22/3, −35/3) | (22/3, −35/3) | (14, −10) |
| CD | (14, −10) | (62/3, −25/3) | (26, −10/3) | (26, 0) |
| DE | (26, 0) | (26, 10/3) | (62/3, 25/3) | (14, 10) |
| EF | (14, 10) | (22/3, 35/3) | (−22/3, 35/3) | (−14, 10) |
| FA | (−14, 10) | (−62/3, 25/3) | (−26, 10/3) | (−26, 0) |

Both cubics evaluate to the same waypoint at each join. The two endpoint derivatives are `3(B₃−B₂)` on the incoming cubic and `3(B₁−B₀)` on the outgoing cubic. Substitution gives the matching vectors below, including the wrap from FA to AB.

| Join | Incoming derivative (x, y, z) | Outgoing derivative (x, y, z) |
| --- | --- | --- |
| A | (0, 0, −10) | (0, 0, −10) |
| B | (20, 0, −5) | (20, 0, −5) |
| C | (20, 0, 5) | (20, 0, 5) |
| D | (0, 0, 10) | (0, 0, 10) |
| E | (−20, 0, 5) | (−20, 0, 5) |
| F | (−20, 0, −5) | (−20, 0, −5) |

For AB at `u=0.5`, the first de Casteljau level averages adjacent controls to `(−26,−5/3)`, `(−70/3,−35/6)` and `(−52/3,−55/6)`. The second gives `(−74/3,−3.75)` and `(−61/3,−7.5)`. Their midpoint is **(−22.5, 12, −5.625)**. The debug draw uses this independently computed coordinate for the pink marker.

The carrier's local +Z axis follows the curve tangent using `atan2(B′.x, B′.z)`. The camera head uses a separate frame whose +Z axis points from the lens pivot to the ball. Its right axis is projected from the carrier onto the lens plane, which keeps the gimbal stable when the ball is directly underneath. The zone samples the ball first so the lens tracks its current pose. A lookup table records cumulative chord lengths at 128 uniform Bézier parameter steps per segment. Each update wraps the requested distance `2t` around the total length, binary searches the table, and interpolates back to the local Bézier parameter. The resulting lap is about 61.066 s. A numerical comparison used the same lap duration for both methods and measured the distance between successive carrier positions.

| Sample interval | Uniform Bézier parameter speed | Arc-length table speed |
| --- | ---: | ---: |
| 0.1 s | 0.985–3.144 m/s | 1.997–2.002 m/s |
| 0.008 s | 0.983–3.144 m/s | 1.986–2.015 m/s |

All six numerical derivative mismatches were below 0.000002 m per unit parameter. A 7,200-pose sweep found no intersections between the four live cables and the checked roof membrane, fascia, liner, trusses, inner ring or light housings.

### Fountain integration and animation principles

[The particle update](src/Particles.cpp) uses explicit Euler with total acceleration `a = (0.65, −9.81, −0.25) m/s²`. It applies `pₙ₊₁ = pₙ + vₙΔt` before `vₙ₊₁ = vₙ + aΔt`. Using fountain-local metres and seconds, start at `p₀=(0,0.86,0)` with `v₀=(1,5,0)`. For the handout's illustrative 0.1 s step:

| Step | Position (m) | Velocity (m/s) |
| --- | --- | --- |
| 1 | (0.1, 1.36, 0) | (1.065, 4.019, −0.025) |
| 2 | (0.2065, 1.7619, −0.0025) | (1.13, 3.038, −0.05) |

In the runtime, 0.01 s Euler substeps keep the trajectory stable across frame rates. Each of the 160 fixed slots starts at a staggered age and is recycled continuously. The azimuth is uniform over a full turn, the initial horizontal speed is 0.55–1.01 m/s, and the lifetime is 0.98–1.24 s. The vertical speed is about 4.37–5.73 m/s, derived from the sampled lifetime so the drop ends at the water surface. Celebration adds up to 0.18 m/s horizontally. Including the largest droplet corner, the conservative radial bound is 2.118 m, inside the basin's 2.135 m apothem. The cart's wheel rotation and barrier timing are coordinated. On the pitch, the ball takes a parabolic arc and the damped net follows through after contact. The delayed fountain response links the plaza event to the goal. Flag displacement follows `0.31u sin(2πu + 2πt/2.45 + φ)` metres, with phases `0, π/2, π, 3π/2` and `u=0` at each pole.

### Phase 1 integration

The Stadium Operations Center adds a foundation, walls, roof, structural posts, windows, fascia, two doorways and storage. Its public approach branches from the parking footpath, and a 2.1 m paved corridor separates the front wall from the service cart lane. A rail separates the lane from the parking stalls. The finished player tunnel connects the pitch-side opening to the path west of the parking lot. The original stadium shell, scoreboard, dugouts, goals, spectator tiers and aisle routes remain in the scene. The Phase 1 review requested populated student identities, a team branch, fewer vertices and display lists for static geometry. Those changes are present in this branch. [Phase 1 review](https://github.com/MajidNami/Computer-Graphics-Fall-2026/pull/8#issuecomment-7260701315) · [Review follow-up](https://github.com/MajidNami/Computer-Graphics-Fall-2026/pull/14#issuecomment-7440167808)

The entrance canopy rotates a fixed 12° about its X hinge. The Operations Center door adds a fixed 65° rotation about Y around the building-local point `(−5.12, 0, 3.78)`. Both use explicit `T(p) · R · T(−p)`. A plan-view arrangement sweep found that every axis-aligned 20 × 20 m square intersects designed terrain, a path or a structure footprint. All 3,116 spectator seats and the two pitch dugouts remain in place. [Canopy](src/Roof.cpp) · [Service door and tunnel](src/Facilities.cpp)

### F12 views

| Crane at 0.2 s after reset | Crane at 5.1 s after reset |
| --- | --- |
| ![Broadcast crane with raised boom](report/phase2-crane-a.png) | ![Broadcast crane with a lowered boom and panned head](report/phase2-crane-b.png) |

| Bézier curve and controls | de Casteljau verification |
| --- | --- |
| ![Cyan closed curve and orange control polygons above the pitch](report/phase2-spidercam-curve.png) | ![Pink sphere on the cyan curve at the independently calculated midpoint](report/phase2-spidercam-midpoint.png) |

| Fountain | Gate at 1.7 m eye height |
| --- | --- |
| ![Droplets over the plaza fountain basin](report/phase2-fountain.png) | ![View from the street into the gate with flags, turnstile and ticket office](report/phase2-gate.png) |

[Operations Center and parking service lane](report/phase2-operations.png) · [Gate at 21:30](report/phase2-night.png)

These images use the CityLab F12 capture handler, with scripted viewer input and fixed camera poses for reproducibility.

### Validation

The local Release runs used Mesa Intel Iris Xe Graphics on Linux. Draw times are CityLab's mean CPU callback times.

| Build | Checker-counted vertices | Mean draw time |
| --- | ---: | ---: |
| Fan shop and parking baseline | 90,545 | 7.16 ms |
| Baseline with seats batched by row | 90,545 | 0.71 ms |
| Phase 2, normal display | 98,617 | 0.88–0.91 ms |
| Phase 2, peak sampled with curve overlay | 99,355 | — |

The final scene uses three textures and 368 colliders. CityLab detected moving geometry and passed the gate, plot bounds and OpenGL checks. The extra sweep took 509 geometry samples at 0.1 s and 0.008 s frame durations, with the debug overlay enabled, across day and night. Reset restored the initial geometry exactly for the same observer. The CityLab collision engine confirmed pedestrian access to the stadium, fan shop, Operations Center and player tunnel. A 22,001-pose service-lane sweep measured at least 0.502 m between the barrier arm and the cart. The fountain maintained 160 live droplets over 120 simulated seconds.

### Contributions and tools

The Phase 1 foundation, including each member's implemented components, is credited below. Mahan supplied the Phase 2 implementation plan and constraints. The plan assigns broadcast animation, curve mathematics and performance review to Amirabbas and facilities, match motion and particles to Mahan for team review and the oral demonstration. Codex assisted with C++ implementation, numerical checks, capture automation and this report. The crane, camera, flags, facilities and particle geometry use original meshes and existing CityLab helpers. The stadium's visual reference and existing artwork sources are documented below.

## Entrance, facilities and goal celebration

The redesign adds the gate-aligned Allianz Arena plaza, ticket court, furnished fan shop, a parking lot with nine parked vehicles and a seven-second goal celebration. The match demonstration alternates Bayern and Barcelona automatically. Press **B** or **N** to choose the next attack. **J**, **K** and **L** end the same buildup with a post hit, crossbar hit or wide shot. Each attack begins at midfield and uses two passes to opposite sides of the pitch before shooting. On the assigned plot the passes end 5–8 m and 5–7 m from the pitch centreline, at 22–34% and 62–72% of the distance from midfield to the goal line. The latest keypress during play is queued until the ball returns. **F8** resets the ball, team order, pass random seed, shot queue and scoreboard.

[Implementation report, paired screenshots and verification](report/redesign/README.md)

[Targeted refinements, goal scoreboard and verification](report/refinements/README.md)

[Landscaping and placement corrections, with before-and-after views](report/landscaping/README.md)

## Sources and licences

Amirabbas built the stadium shell, roof, seating and grounds. Mahan implemented the pitch, goals, equipment and ticket booth. The [architecture note](ARCHITECTURE.md) records the remaining ownership and stages.

The project uses CityLab's template and SDK. Allianz Arena, Munich is the architectural reference. The ticket office sign uses Vazirmatn, and the billboard uses the supplied شهر فرش artwork. [Allianz Arena interior reference](https://allianz-arena.com/de/galleries/2018/bauarbeiten-sommer-2018_3) · [Bundled font licence](../../tools/staff/fonts/README.md) · [Billboard artwork](assets/shahr-farsh-billboard.png)

Codex assisted with bootstrapping, selected geometry, the ticket booth, entrance billboard, fan shop and parking lot, CityLab validation, and the Phase 1 report and transform captures.
