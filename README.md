# lyapunov – a 2D/3D Lyapunov fractal generator
<img src="seq-AB.png" width="250" height="250" align="right" />

These programs are in this repo:
## lyapunov
### Requirements
* a C++20 compiler with OpenMP: `g++` >= 11 (OpenMP/libgomp is included); with clang install `libomp` additionally
* `cmake` >= 3.20
* a libc with `getopt()` support
* optional: Python 3 + Pillow (for the tour script `scripts/cube_tour.py`),
  matplotlib (for the warp plot `scripts/warp_theta.py`), `ffmpeg` (for GIF/MP4 previews)

Install the packages:
* Debian/Ubuntu: `sudo apt install cmake g++ make` (optionally `sudo apt install python3-pil ffmpeg`)
* Fedora: `sudo dnf install cmake g++ make` (optionally `sudo dnf install python3-pip ffmpeg`)
* Arch: `sudo pacman -S cmake gcc make` (optionally `sudo pacman -S python-pil ffmpeg`)
* FreeBSD: `pkg install cmake` (the base clang has C++20 and OpenMP/libomp)
* OpenBSD: `pkg_add cmake gcc` (the base clang has no OpenMP at all, so use the gcc from the ports, e.g. `CC=gcc15 CXX=g++15 cmake ...`)
* NetBSD: `pkgin install cmake` (and `pkgin install gcc` if the base clang lacks OpenMP, then `CC=... CXX=... cmake ...`)
* macOS: `brew install cmake gcc` plus the Xcode Command Line Tools (`xcode-select --install`); the Apple clang has no OpenMP, so use the Homebrew g++, e.g. `CC=gcc-14 CXX=g++-14 cmake ...`
* Windows: MSYS2 — `pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake make` (run the build in the UCRT64 shell; the MinGW g++ has OpenMP). Alternatively use the MinGW toolchain bundled with CLion.

### Compilation

Use `cmake`:
```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```
The executables end up in `build/`: `lyapunov`, `gen-ab-sequences`, `gen_zoom`, `gen_poses`, `lissa_overview`.

### Running
```
Generate a Lyapunov fractal as PPM or 3df to stdout.

Usage: lyapunov [-W width] [-H height] [-f frames] [-s sequence] [-i max_iter]
     [-t fractal_type ] [-o output_filename_base] [-O format]
   { [-c center_x:center_y:size] | [-x min_x] [-X max_x] [-y min_y] [-Y max_y] } [-z min_z] [-Z max_z]
     [-C value] [-D value] [-E value] [-F value]

	-h, --help : print this help and exit
	-W width, --width : width of image in pixel (default: 800)
	-H height, --height : height of image in pixel (default: 800)
	-f frames, --frames : number of frames or size in in z direction
	-G start:end, --frame-range : render only the frames in the range [start, end) of the -f frames
	                               (frame numbers and timing use the total -f count, useful for
	                               rendering chunks in parallel; default: all frames)
	-s seq, --sequence : AB or ABC sequence for fractal (default: "BBBABBAAAAAA")
	-i iter, --iterations : iterations per pixel (default: 1000)

	-t type, --type : fractal type (default: plain, run "-t help" to get a list of types)
	-o outfile, --output : basename of the output file (stdout if not given)
	                      These patterns are replaced: {s}: sequence, {i}: iter, {f}: frame_nr
	-r command, --post-frame-cmd : run a shell command after each written frame (pnm/ppm only, requires -o)
	                               Patterns: {s}: sequence, {i}: iter, {f}: frame_nr, {o}: output file name
	-O format, --format : either "pnm" for image (series) or "3df" for 3D voxel file (default: "pnm")

	-c cx:cy:x_size, --center : center coordinates and size.
	   The x, X, y and Y values will be calculated from them automatically:
	-x min_x, --min-x : minimum x value (default: 2.400000)
	-X max_x, --max-x : maximum x value (default: 3.999000)
	-y min_y, --min-y : minimum y value (default: 3.999000)
	-Y max_y, --max-y : maximum y value (default: 2.400000)
	-z min_z, --min-z : 3rd dimension: (start) value of z. (selected by "C" in sequence string. default: 2.500000)
	-Z max_z, --max-z : maximum value of z (default: 4.000000)
	-C value, --dim-c : value for 3th dimension (default 2.500000)
	-D value, --dim-d : value for 4th dimension (default 3.700000)
	-E value, --dim-e : value for 5th dimension (default 3.000000)

	-p params[,...], --params : comma-separated list of additional numerical parameters for -t
	-w warp, --warp : warp of the image window (only with the flight types 6sides, wander, rotor;
	                  supported: wavy, noise, inversion, mobius, swirl, twist, zoom)
	-P params[,...], --warp-params : comma-separated list of numerical parameters for -w
	-A, --animate-warp : animate the warp over the frames (see -t help)
	--grid[=font,size,fg,bg] : draw and label coordinate lines on the rendered PPM frames
	                           (supported: plain, circle, zoom, tileable, tileable-loop, and the flight types
	                           6sides, wander, rotor;
	                           font 16, 20, 24 or 32, default 16; grid size dense, medium or sparse, default medium;
	                           fg/bg #RRGGBB, default #FFFFFF/#000000; trailing parameters may be omitted).
	                           Colors: a = fg, b = fg with the red channel halved (#7fffff for white);
	                           for the flight types also c lines are drawn, using fg with the green
	                           channel halved (#ff7fff for white)
```

<img src="seq-ABAAAAB.png" width="250" height="250" align="right" />

#### Fractal types
* `plain`  : just a 2D image or an animation of a linear flight through the 3D cube
* `threeplanes`: generates always 3 images as cross-sections through the center of the three-dimensional ABC parameter space.
* `6sides` : tilts the (A,B) slice at `C=cmin` about 6 cube edges (90 degrees each, axes A,C,B,A,C,B), visiting all 6 faces of the ABC cube. `-p [rotate][,ease]`: rotate 1: the window rotates 180 degrees in the plane over the animation (seamless loop); ease 1: smoothstep timing, the window settles at every face; ease 2: quaternion Catmull-Rom path through the faces (continuous axis blend, cruise).
* `wander` : the window center wanders along a closed Catmull-Rom spline through N random keyframes (uniformly random centers inside the ABC cube, random orientations, constant cruise speed), seamless loop. `-p [keyframes][,seed][,scale]` (default `6,0,1.0`; keyframes >= 3, the same seed reproduces the same tour, scale = window size relative to a cube face, < 1 = zoom).
* `rotor` : the (A,B) slice at `C=0.5` (A vertical, B horizontal in the image) spins in place about an axis through the cube center, a whole number of full turns over the animation, seamless loop. `-p [ax,ay,az][,turns]` (default `1,0,0,1`: the A axis, one turn; e.g. `1,1,1` = the space diagonal).
* `circle` : values for C and D form a circle: Center is at `(z_min + z_max)/2`, D.  Radius is `abs(z_max-z_min)/2`.
* `sphere` : a sphere in the ABC cube. D+E can form a circle in animation mode.
* `tileable` : A and B each trace a full circle in the parameter plane, so the image repeats seamlessly in both directions (wallpaper).
* `tileable-loop` : like `tileable`, plus C+D trace a circle over the frames (`-f <frames>`), so the animation loops seamlessly (frame N = frame 0).
* `zoom` : animated fly-through into the (A,B) plane: over the whole animation the rectangle is scaled about its center (total zoom factor, final frame scale relative to frame 0) and rotated (total degrees), configured via `-p <total_zoom>,<total_rotation>` (default `0.1,360`).
* `wavy` : the plain (A,B) plane with a sinusoidal warp (A wobbles along the columns, B along the lines, woven wave pattern), configured via `-p <freq_a>,<amp_a>,<phase_a>[,<freq_b>,<amp_b>,<phase_b>]`: frequency = number of waves per image axis (1 = one wave), amplitude = fraction of the image size (0.02 by default), phase in degrees (360 = one wave); the B triple defaults to the A values (default `1,0.02,0`).
* `noise` : the plain (A,B) plane warped by 2D Perlin noise, configured via `-p <frequency>,<amp_a>,<amp_b>[,<seed>]`: frequency = number of noise cells per image axis (1 = one cell), amplitude = fraction of the image size (0.333 by default), optional seed (default `3,0.333,0.333,0`).
* `inversion` : the plain (A,B) plane, but the points are reflected about a fixed circle: for each point the distance `d` and angle from the circle center are computed, then projected to the radius `R²/d` at the same angle (`P' = C + R²·(P−C)/|P−C|²`), configured via `-p [center_a,center_b[,radius]]` (default: window center, radius half of the A range, i.e. half the image size).

#### Warps (combine with a flight type via `-w`)

A warp distorts the image window (in normalized window coordinates) before the flight mapping, so every warp can be combined with every flight type (`6sides`, `wander`, `rotor`):

```
lyapunov -t <flight> -w <warp> -p <flight params> -P <warp params>
```

The warps have the same shape and parameter meaning as the plain-plane types above, with the amplitudes/center/radius given as fractions of the window size:

* `wavy` : sinusoidal warp — `-P <freq_a>,<amp_a>,<phase_a_deg>[,<freq_b>,<amp_b>,<phase_b_deg>]` (default `1,0.02,0`)
* `noise` : 2D Perlin noise warp — `-P <frequency>,<amp_a>,<amp_b>[,<seed>]` (default `3,0.333,0.333,0`)
* `inversion` : reflection of the window about a fixed circle — `-P [center_a,center_b[,radius]]` (default `0.5,0.5,0.5`: window center, radius half of the window height)
* `mobius` : hyperbolic lens (Poincare-disk Moebius transform): the content is pulled toward `(tx,ty)` while the opposite side is compressed conformally (unlike inversion, the inside stays inside) — `-P [tx,ty][,radius]` (default `0.15,0,0.5`)
* `swirl` : vortex about the window center, the twist angle grows exponentially with the distance (the center is almost undisturbed, the border is strongly wound up) — `-P <twist_degrees>[,radius][,decay]` (default `180,0.7071,3`)
* `twist` : rotates the window about its center by an angle proportional to the square of the distance (the center stays fixed, the border winds up) — `-P <twist_degrees>[,radius]` (default `180,0.7071`: full twist at the window corner)
* `zoom` : scale and rotate the window about its center over the animation — `-P <total_zoom>,<total_rotation_degrees>` (default `0.1,360`)

With `-A`, a warp is **animated**: its main effect (amplitude, twist angle, lens
center) ramps up linearly from 0 at the first frame to the full `-P` value at
the last frame (supported by `wavy`, `noise`, `mobius`, `swirl` and `twist`;
`zoom` is already animated over the frames, `inversion` has no sensible ramp).
For `wavy`, the phases instead sweep one full wave (360 degrees) over the
animation: the wave travels, and with integer frequencies the last frame
matches the first (seamless loop).

Warp examples (all: one 6-sides cruise frame, ease 2, frame 128 of 512, sequence ABBCAC; generated at 512x512 and scaled down to 50%):

<img src="img/warp-twist-ABBCAC.png" width="256" height="256" align="right" />

`lyapunov -W 512 -H 512 -i 400 -s ABBCAC -t 6sides -p 0,2 -f 512 -G 128:129 -w twist -o twist-{f}`

<br clear="all" />

<img src="img/warp-swirl-ABBCAC.png" width="256" height="256" align="right" />

`lyapunov -W 512 -H 512 -i 400 -s ABBCAC -t 6sides -p 0,2 -f 512 -G 128:129 -w swirl -P 180,0.7071,1 -o swirl-{f}`

<br clear="all" />

<img src="img/warp-mobius-ABBCAC.png" width="256" height="256" align="right" />

`lyapunov -W 512 -H 512 -i 400 -s ABBCAC -t 6sides -p 0,2 -f 512 -G 128:129 -w mobius -o mobius-{f}`

<br clear="all" />

The rotation angle theta(r) of the `twist` and `swirl` warps as a function of the distance r from the window center (`scripts/warp_theta.py`, SVG):

<img src="img/warp-theta-example.svg" width="256" height="256" align="right" />

`python scripts/warp_theta.py -t 90 -t 180 -t 360 -s 180,0.7071,1 -s 180,0.7071,3 -s 180,0.7071,6 -o img/warp-theta-example.svg`

(three twist curves: 90, 180 and 360 degrees; three swirl curves: 180 degrees with decay 1, 3 and 6; radius 0.7071 = the window corner in all curves)

<br clear="all" />

#### File formats
* ppm : portable pixmap image, or series of images
* 3df : 3D voxel file, suitable for POV-Ray renderer and others

Animations can be viewed via ImageMagick's `animate` command-line tool (if not too big, because all images must fit in RAM!):
```
animate -delay 5 -verbose ani-*.ppm
```
or by converting them to a video file, e.g. with ffmpeg:
```
ffmpeg -i ani-ABCD-%03d.ppm -r 25 ani.mp4
```

### Examples

### threeplanes

The `threeplanes` fractal type generates three orthogonal cross-sections
through the center of the three-dimensional ABC parameter space.

It produces three separate PPM images:

- `<output>-AB.ppm`: A/B plane, with C fixed at its midpoint.
- `<output>-AC.ppm`: A/C plane, with B fixed at its midpoint.
- `<output>-BC.ppm`: B/C plane, with A fixed at its midpoint.

The image dimensions are derived from the corresponding axis resolutions:

| Image | Width | Height |
|-------|------:|-------:|
| AB    | `-W` (B resolution) | `-H` (A resolution) |
| AC    | `-f` (C resolution) | `-H` (A resolution) |
| BC    | `-f` (C resolution) | `-W` (B resolution) |

For example:

```bash
lyapunov -t threeplanes -H 512 -W 768 -f 256 -o slices
```

#### Circle animation
<img src="img/anim-circle-ABCDBBCDDA.gif" align="right">

`lyapunov -W 320 -H 320 -f 320 -t circle -s ABCDBBCDDA -c 3.48:3.48:1 -z 3.1 -Z 3.6 -D 3.375 -o ani-{s}-{f}`

<br clear="all">

#### Sphere
<img src="img/sphere-2222-ABCBBACC-thumb.jpg" width="512" height="256" align="right" />

`lyapunov -W 1024 -H 512 -t sphere -x 3.2 -X 3.8 -y 3.2 -Y 3.8 -z 3.1 -Z 3.8 -s ABCBBACC -o sphere.ppm`

This image is a "spherical mapping" that can be used e.g. with POV-Ray to render a 3D image, see <code>pov/</code> subdirectory.

<img src="pov/sphere.jpg" width="256" height="256" />


Animation: https://github.com/user-attachments/assets/938d0b7e-1d54-40de-93c9-f0879bf6ffdf

A second animation example is in the pov/ directory.


<br clear="all" />

#### Tileable
<img src="img/tileable-ABABC.png" width="256" height="256" align="right" />

`lyapunov -W 256 -H 256 -s ABABC -t tileable -o tileable.ppm`

This image tiles seamlessly in both directions (wallpaper): the left edge continues at the right edge and vice versa, the same for top and bottom.

<br clear="all" />

#### Wavy
<img src="img/A0,0020_B0,0060.png" width="256" height="256" align="right" />

`lyapunov -W 512 -H 512 -i 400 -s ABBABA -x 3.0 -X 4.0 -y 4.0 -Y 3.0 -t wavy -p 10,0.002,0,10,0.006,0 -o wavy.ppm`

The (A,B) plane with a sinusoidal warp: 10 waves per axis, amplitude of A is 2% of the image size, amplitude of B 6%, phase 0 degrees for both.

A 6x6 grid of these images (amplitude of A 0.000...0.010 in the rows, amplitude of B 0.000...0.010 in the columns, 10 pixel gap, each image labeled with its amplitudes): [montage-6x6.png](img/montage-6x6.png)

<br clear="all" />

#### Noise
<img src="img/noise-ABBABA-thumb.png" width="256" height="256" align="right" />

`lyapunov -W 512 -H 512 -i 400 -s ABBABA -t noise -o noise.ppm`

The (A,B) plane warped by 2D Perlin noise, configured via `-p <frequency>,<amp_a>,<amp_b>[,<seed>]` (default: `3,0.333,0.333,0`).

<br clear="all" />

#### Inversion
<img src="img/inversion-ABBABA-thumb.png" width="256" height="256" align="right" />

`lyapunov -W 512 -H 512 -i 400 -s ABBABA -t inversion -p 3.2,3.8 -o inversion.ppm`

Every point of the (A,B) plane is reflected about the fixed inversion circle: the distance `d` and the angle from the circle center are computed, then the point is projected to the radius `R²/d` at the same angle (`P' = C + R²·(P−C)/|P−C|²`). Configured via `-p [center_a,center_b[,radius]]` (default: window center, radius half of the A range, i.e. half the image size).

<br clear="all" />

#### SixSides
`lyapunov -W 512 -H 512 -i 400 -s ABBABA -f 240 -t 6sides -x 3.1 -X 3.7 -y 3.7 -Y 3.1 -z 3.1 -Z 3.7 -o 6sides-{f}`

<img src="img/anim-6sides-ABBCAC.gif" align="right" />

The (A,B) slice at `C=cmin` is hinged at a cube edge and tilted by 90 degrees to the next face, six times in a row (axes A,C,B,A,C,B): the tour visits all 6 faces of the ABC cube — `C=cmin`, `B=bmax`, `A=amax`, `C=cmax`, `B=bmin`, `A=amin` — and ends back at the start face (window rotated 180 degrees). Between two faces the image is a tilted slice through the cube. The animation shows the tour (sequence ABBCAC, values 3.1…3.7).

<!-- <img src="img/anim-6sides-ABBCAC-rotate.gif" align="right" /> -->

With `-p 1` (parameter `rotate`) the window additionally rotates 180 degrees in the plane over the whole animation, compensating the net rotation of the 6 tilts, so the animation loops seamlessly.



`lyapunov -W 512 -H 512 -i 400 -s ABBCAC -f 240 -t 6sides -p 1 -x 3.1 -X 3.7 -y 3.7 -Y 3.1 -z 3.1 -Z 3.7 -o 6sides-{f}`

The second `-p` parameter `ease` replaces the constant angular speed of each tilt by a smoothstep (3t^2-2t^3), so the window settles at every face and the tour feels fluid:

`lyapunov -W 256 -H 256 -i 400 -s ABBCAC -f 256 -t 6sides -p 1,1 -x 3.1 -X 3.7 -y 3.7 -Y 3.1 -z 3.1 -Z 3.7 -o 6sides-{f}`

With `ease=2` the tour follows a quaternion Catmull-Rom path through the 6 face poses: the rotation axis blends continuously between the tilts, so the window glides around the cube without stopping at the faces (the path is also smooth across the loop point):

`lyapunov -W 256 -H 256 -i 400 -s ABBCAC -f 256 -t 6sides -p 1,2 -x 3.1 -X 3.7 -y 3.7 -Y 3.1 -z 3.1 -Z 3.7 -o 6sides-{f}`

The motion of the image plane through the ABC cube is also visualized geometrically: the window (square, red/green arrows = its u/v orientation from the top-left corner) swinging around the cube, drawn as a wireframe in perspective view (orange = current hinge edge for ease 0/1). The animations below use exactly the poses of the fractal render: the poses are dumped by `gen_poses` (e.g. `gen_poses -t 6sides -p 1,2 -f 256 -o poses.txt`) and the tour is rendered from the pose file by `scripts/cube_tour.py` (PIL; `--title` sets the title text):

* without rotate: [ease=0](img/6sides-ease0.mp4) &nbsp; [ease=1](img/6sides-ease1.mp4) &nbsp; [ease=2](img/6sides-ease2.mp4)
* with rotate: [ease=0](img/6sides-ease0-rotate.mp4) &nbsp; [ease=1](img/6sides-ease1-rotate.mp4) &nbsp; [ease=2](img/6sides-ease2-rotate.mp4)

<br clear="all" />

#### Wander
`lyapunov -W 512 -H 512 -i 400 -s ABBCAC -f 256 -t wander -p 10,12345,1.0 -x 3.2 -X 3.8 -y 3.2 -Y 3.8 -z 3.2 -Z 3.8 -o wander-{f}`

<img src="img/anim-wander-ABBCAC.gif" align="right" />

The window center flies along a closed Catmull-Rom spline through 10 random keyframes (seed 12345, for reproducibility): the keyframe centers are uniformly random inside the ABC cube (here A=B=C=3.2…3.8), their orientations random, and the tour travels at constant cruise speed, so the animation loops seamlessly (frame N = frame 0). `scale` = 1.0 makes the window the size of a cube face; smaller values zoom in, larger ones zoom out. The motion of the image window is also visualized geometrically (generated the same way as for `6sides` and `rotor`, via `gen_poses` and `scripts/cube_tour.py`, including the spline and the keyframes):

* pose tour (window in the wireframe cube): [full tour (all 10 keyframes and the path)](img/wander-tour.mp4)

<br clear="all" />

#### Rotor
`lyapunov -W 512 -H 512 -i 400 -s ABBCAC -f 256 -t rotor -p 1,0,0 -x 3.2 -X 3.8 -y 3.2 -Y 3.8 -z 3.2 -Z 3.8 -o rotor-a-{f}`

<img src="img/anim-rotor-diag-ABBCAC.gif" align="right" />

The (A,B) slice at `C=0.5` (A vertical, B horizontal in the image) spins in place about an axis through the cube center: here the A axis, so the slice flips vertically. The axis is given as a direction vector: `-p 0,0,1` = the C axis (the slice rotates in its own plane), `-p 1,1,0` = a face diagonal, `-p 1,1,1` = the space diagonal, and the fourth parameter is the number of full turns (default 1), so the animation loops seamlessly. The animation with the space diagonal:

<br clear="all" />

* fractal: [A axis](img/rotor-a.mp4) &nbsp; [space diagonal](img/rotor-diag.mp4)
* pose tour (window in the wireframe cube): [A axis](img/rotor-a-tour.mp4) &nbsp; [space diagonal](img/rotor-diag-tour.mp4)

<br clear="all" />

#### Warped flight (warp + flight combination)
`lyapunov -W 160 -H 160 -i 400 -s ABBCAC -f 96 -t 6sides -p 0,2 -w inversion -o warp-{f}`

<img src="img/anim-6sides-inversion-ABBCAC.gif" align="right" />

The 6-sides cruise (`-t 6sides`, ease 2) with the image window reflected about a circle in the window plane (`-w inversion`, default circle: window center, radius half of the window height). Any warp (`wavy`, `noise`, `inversion`, `mobius`, `swirl`, `twist`, `zoom`) can be combined with any flight type (`6sides`, `wander`, `rotor`); the flight parameters go to `-p`, the warp parameters to `-P`.

The rotor (A axis, one full turn) with a Perlin noise warp, 512x512, 256 frames:

`lyapunov -W 512 -H 512 -i 400 -s ABBCAC -f 256 -t rotor -w noise -P 3,0.1,0.1,5 -o rotor-noise-{f}` &rarr; [rotor-noise](img/rotor-noise.mp4)

The rotor (A axis, one full turn) with a sinusoidal warp (4 waves per axis,
amplitude 5% of the window), 512x512, 512 frames — static (the wave is fixed
in the window) and animated via `-A` (the wave travels: the phases sweep one
full wave, seamless loop for integer frequencies):

`lyapunov -W 512 -H 512 -i 400 -s ABBCAC -f 512 -t rotor -w wavy -P 4,0.05,0 -o wavy-{f}` &rarr; [wavy](img/anim-rotor-wavy-ABBCAC.mp4)

`lyapunov -W 512 -H 512 -i 400 -s ABBCAC -f 512 -t rotor -w wavy -P 4,0.05,0 -A -o wavy-{f}` &rarr; [wavy, animated](img/anim-rotor-wavy-animated-ABBCAC.mp4)

The same pair with the twist warp: static (the full 180-degree twist in every
frame) and animated (the twist winds up from 0 to 180 degrees over the
frames):

`lyapunov -W 512 -H 512 -i 400 -s ABBCAC -f 512 -t rotor -w twist -P 180 -o twist-{f}` &rarr; [twist](img/anim-rotor-twist-ABBCAC.mp4)

`lyapunov -W 512 -H 512 -i 400 -s ABBCAC -f 512 -t rotor -w twist -P 180 -A -o twist-{f}` &rarr; [twist, animated](img/anim-rotor-twist-animated-ABBCAC.mp4)

<br clear="all" />

## gen-ab-sequences
Prints all non-repetitive AB sequences (that starts with A) to stdout. Sequences starting with B would produce the same images as the sequences with all A's and B's interchanged, except mirrored by the x=y axis.

## gen_zoom
Prints a lot of command lines for the "lyapunov" program to stdout. Running these programs would create a lot of images that shows a lyapunov fractal zoom.

## gen_poses
Dumps the image window poses (position and orientation per frame, plus the path's auxiliary data: the wander path curve and keyframes, the 6sides hinge edge) of the `6sides`, `wander` and `rotor` flight types to stdout or a file: `gen_poses -t <6sides|wander|rotor> [-p params] [-f frames] [-o outfile]`. The poses are exactly the ones used by the fractal render, so the tour visualizations generated by `scripts/cube_tour.py` (which reads the pose file) need no own copy of the path math.

