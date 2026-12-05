# ManpWIN

ManpWIN is a Windows fractal exploration and rendering application supporting a wide range of two-dimensional and three-dimensional fractals, from extreme Mandelbrot deep zooms and complex dynamical systems to geometric and recursive constructions. It features perturbation theory, optional Bilinear Approximation (BLA) acceleration, high-precision arithmetic, slope rendering, and a multithreaded formula parser.

The project combines decades of fractal development with a modern CMake-based build system, providing a powerful platform for both visual exploration and mathematical research into deep-zoom fractals and experimental formulae.

This repository contains a fully reproducible CMake-based build system supporting consistent Debug and Release builds with Visual Studio 2022.

---

## Version 4.07

ManpWIN 4.07 significantly expands fractal exploration with Quasi-Fuchsian and Kleinian limit sets, Doyle Spirals, and 27 three-dimensional recursive construction subtypes. It also introduces interactive 3D viewing, configurable lighting, perspective projection, and enhanced animation for the Menger Sponge family.

---

## Recent Improvements (4.07)

### Quasi-Fuchsian and Kleinian Fractals

* Added Kleinian and Quasi-Fuchsian limit sets using adaptive depth-first traversal of Möbius transformations.
* Added colour splitting, multiple colour modes, and selectable rendering methods.
* Improved fine-detail rendering, performance, progress reporting, and support for unlimited node processing.
* Expanded the default fractal database and corrected a longstanding Apollonian IFS orbit-update and colouring fault that caused stray pixels.

### Doyle Spirals and Enhanced Circle Rendering

* Added Doyle Spirals with 15 rendering modes covering circles, hexagons, and soap bubbles.
* Introduced outline, filled, classic 3D, glossy colour, and silver rendering, with configurable lighting, specular highlights, and two-bubble rendering.
* Extended enhanced circle rendering to Apollonian Circles and Circles Fractal.

### Menger Sponges and Recursive 3D Constructions

* Added 27 three-dimensional fractal subtypes, including classical sponges, all five Platonic solids, crystal formations, spherical constructions, and recursive cubic structures.
* Implemented memory-efficient recursive geometry generation with Z-buffer hidden-surface removal.
* Added Generalised Recursive Construction with eight selectable geometric primitives, thirteen child arrangements, and configurable central object rules, scaling, and spacing.
* Added Rotated and Curved Spiral Constructions with individual primitive rotation, surface curvature, and connecting rods.
* Implemented five selectable colour modes across all 27 subtypes, including palette-based colouring and a twelve-colour construction palette.

### Interactive 3D Viewing and Animation

* Added interactive rotation and lighting controls with live fractal previews, automatic scaling, and adjustable preview depth.
* Added mouse-controlled rotation about all three axes, perspective projection, and configurable main, ambient, and fill lighting.
* Introduced a reusable 3D transformation and lighting structure independent of ordinary fractal parameters, providing a foundation for future support of other fractal families.
* Extended PAR file support to preserve rotation, lighting, and perspective settings.
* Added 3D parameter animation of rotation, lighting, perspective, and recursion depth.

These interactive 3D viewing and animation capabilities are currently available for all 27 Menger Sponge subtypes.

### Corrections and General Improvements

* Corrected incorrect degree parameter assignments in several Tierazon fractals.
* Fixed incorrect parameter names in parameter animation dialogues and corrected animation restart handling when starting from a non-zero frame.
* Improved status reporting, colour control, and rendering efficiency.
* Expanded the help system with new fractal documentation, illustrations, parameter descriptions, and updated acknowledgments.

---

## Previous Release Highlights

### Version 4.06a

* Added five classic Fractint fractal types: Halley, Julibrot, Tim's Error, Icons3D, and DivideBrot5, including Julibrot support for powers up to 20.
* Introduced the sixteen-member Rings family with five colouring selections and experimental Four Corner rendering, and extended high-precision rendering support.
* Rebuilt GMP/MPFR with thread-safe MPFR and replaced BigTrig with native MPFR functions.
* Extended templated arithmetic, improved DD/QD numerical handling, accelerated Tetration, and introduced fractal-specific precision cutovers.
* Improved Fractint PAR compatibility, documentation, and build reliability.

### Version 4.06

* Added Inverse Julia for powers 2–20 with Breadth First, Depth First, Random Walk, and Random Run methods, animation, and real-time exploration for Mandelbrot and Power fractals.
* Introduced dedicated fractal transformations, including coordinate-system, affine, Möbius, Joukowski, and Twist transformations.
* Improved rotated zooming, parameter persistence, and Fractint six-corner geometry, rotation, skew, and horizontal magnification.
* Improved Fractint compatibility, palette and filter handling, symmetry, and rendering of legacy fractals, including Magnet, Frothy Basin, and IFS examples.
* Improved progress reporting, cancellation, and safeguards against runaway calculations.

For the full revision history, see [Revision History](HTMLHelp/html/manp7qy8.htm).

---

## ✨ Features

* Mandelbrot and related fractals
* Extreme deep-zoom rendering using perturbation theory, with optional Bilinear Approximation (BLA) acceleration for improved performance
* Multithreaded rendering engine
* Multithreaded formula parser
* Slope derivative rendering modes
* Fractint palette support
* PNG export
* Advanced plotting modes
* Hypercomplex fractal support
* High-precision arithmetic (MPFR, double-double, quad-double)
* Template-based parser and arithmetic framework supporting unified fractal semantics
* Preservation of legacy algorithms with modern execution architecture
* True colour rendering
* Support for many fractal types including Mandelbrot, Julia, Burning Ship, Julibrot, and the 16 Rings subtypes
* TieraZon and Flarium orbit-based colouring filters
* Clouds orbit-density rendering with greyscale and palette-based display modes
* Rings Orbit Sum, Contours, Orbit Trap, Convergence, and experimental Four Corner rendering
* Quasi-Fuchsian and Kleinian limit sets with depth-first traversal and multiple colour modes
* Doyle Spirals and enhanced circle, hexagon, and soap-bubble rendering
* Menger Sponges and recursive 3D constructions with interactive rotation, lighting, perspective, and animation

---

## 🔬 Use Cases

ManpWIN is designed for both visual exploration and mathematical experimentation:

- Deep zoom Mandelbrot and fractal structure analysis
- Perturbation-based extreme scale rendering
- Investigation of orbit behaviour and numerical stability
- Custom formula experimentation via VM-based parser
- Exploration of Kleinian limit sets and spiral geometry
- Interactive exploration and animation of recursive 3D constructions
- Educational demonstrations of fractal dynamics

---

## 🖼️ Example Output

### High-Precision Fractal Rendering

![Fractal](Docs/images/fractal.png)

### ManpWIN Interface

![ManpWIN UI](Docs/images/fractal_ui.jpg)

## 🎬 Animation

[![Watch Animation](Docs/images/jewels_preview.png)](Docs/videos/Jewels.webm)

👉 [Download animation file (WEBM, ~5 MB)](Docs/videos/Jewels.webm)

### Inverse Julia Animation

[![Watch Inverse Julia Animation](Docs/images/InverseJulia_preview.png)](Docs/videos/InverseJulia.webm)

👉 [Download animation file (WEBM)](Docs/videos/InverseJulia.webm)

---

## 📊 Project Status

ManpWIN has reached a stable and reproducible build state with a fully functional multithreaded rendering pipeline.

### Current State

- ✔ Deterministic rendering across Mandelbrot, perturbation, and formula modes
- ✔ Stable multithreaded execution (worklist + parser)
- ✔ Verified Debug and Release builds via CMake + Visual Studio 2022
- ✔ Verified extreme deep zoom rendering using perturbation theory and high-precision arithmetic
- ✔ Ongoing collaboration and interest from the mathematical community
- ✔ Improved numerical stability across multiple arithmetic types (MPFR, DD, QD)
- ✔ Interactive 3D viewing and animation for all 27 Menger Sponge subtypes

---

## 🏗️ Build Requirements

- Windows 10/11  
- Visual Studio 2022 (with C++ tools)  
- CMake ≥ 3.23  
- vcpkg installed at:

```text
C:\vcpkg
```
---

## ⚙️ Build Instructions

### 1. Clone repository

```bat
git clone https://github.com/PaulTheLionHeart/manpwin.git
cd manpwin
```

---

### 2. Configure (CMake + vcpkg)

```bat
  cmake -B build -S . ^
  -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake ^
  -DVCPKG_TARGET_TRIPLET=x64-windows-static
```


The `x64-windows-static` triplet is recommended because it produces a self-contained executable without requiring MPFR or other third-party runtime DLLs.

---

### 3. Build

Release:
```bat
cmake --build build --config Release
```

Debug:
```bat
cmake --build build --config Debug
```

---

### 4. Run

Release:
```bat
build\Release\ManpWIN64.exe
```

Debug:
```bat
build\Debug\ManpWIN64.exe
```

---

### Alternative (recommended)

```bat
build_release.bat
build_debug.bat
```

---

## 📁 Project Structure

```
ManpWIN/
├─ ManpWIN64/     # Main application sources
├─ parser/        # Formula parser engine
├─ pnglib/        # PNG implementation
├─ ZLib/          # Compression support
├─ qdlib/         # Quad-double arithmetic
├─ MPEG/          # MPEG support
├─ CMakeLists.txt # Root build configuration
```

### External Dependencies (via vcpkg)

- MPFR
- GMP
- libpng
- zlib

---

## 🧯 Troubleshooting

**Missing pnglib.lib:**  
Reconfigure CMake and ensure pnglib builds as STATIC.

**MPFR / GMP errors:**  
Ensure vcpkg is installed and toolchain is set.

**Blank screen:**  
Ensure .rc files are included.

**Debug vs Release mismatch:**  
Check runtime library consistency.

---

## 🐉 Dragon Slayer Timeline

A chronological record of major battles during the ManpWIN modernisation.

- 🐲 Repository archaeology — removed legacy and duplicate source files  
- ⚔️ CMake resurrection — rebuilt modular build architecture  
- 🧱 pnglib integration — fixed missing target + linker language issues  
- 🔗 MPFR linking battle — resolved dependency integration via vcpkg  
- 🪟 Resource restoration — fixed blank screen by restoring `.rc` compilation  
- 🧠 Parser evolution — multithreaded formula parser stabilised  
- 🎯 Plotting expansion — new slope rendering + plotting modes added  
- 🐛 Debug infinite loop hunt — tracked worklist spin behaviour  
- 🎨 Palette parser fix — vector migration introduced subtle indexing bug  
- 🧩 Solid guessing initialization bug — uninitialised variable causing lock  
- ⚙️ CRT conflict resolution — `/NODEFAULTLIB:LIBCMTD` investigation  
- 🏰 First stable reproducible CMake build — Debug + Release verified  
- 🏷 Milestone tagged — historic stabilisation snapshot captured  
- 🧭 Stability phase reached — deterministic behaviour restored  
- 🔬 Research interest — project now attracting mathematical exploration  
- 🐉 Perturbation dragon — fixed uninitialised power causing incorrect rendering after toggling  
- 🧮 Arithmetic stabilisation — improved trig behaviour across DD/QD/MPFR  
- 🧱 Template foundation — introduced templated framework for future fractal expansion  
- 🧠 Semantic unification — parser/trig arithmetic consolidated via templates
- 🐉 Layer discipline restored — VM, dispatch, and semantic layers separated cleanly
- 🔮 Transcendental perturbation groundwork — infrastructure prepared for future symbolic perturbation research
- 📊 Status Information modernisation — improved progress reporting and diagnostics
- 🧵 Thread progress overhaul — status reporting now reflects the slowest active worker thread
- 📚 Documentation refresh — Status Information help page and keyboard documentation updated
- 🧭 Deep zoom expedition — tracked and eliminated long-standing perturbation teleporting
- 🛰 Reference orbit refinement — improved perturbation reference generation and rebasing
- 🧩 Hidden missing `else` — restored correct rebasing when BLA is disabled
- 🌊 KFR smoothing restored — preserved smoothing values when reading and writing `.KFR` files
- 📋 Metadata consistency — parameter dialogues now correctly rebuild fractal metadata across all new fractal families
- 🧮 DD/QD trig repair — fixed transcendental arithmetic issues affecting TieraZon fractals
- 🧊 3D rendering restored — corrected effective thread handling in pixel and perturbation modes
- 🧵 Thread lifecycle cleanup — removed completion races and simplified worker startup/shutdown handling
- 🐉 CPixel audit — verified strip ownership, symmetry, worklists, arithmetic initialisation, and rendering lifecycle
- 🎨 Filter unification — shared ordinary filter behaviour across pixel, perturbation, and derivative slope rendering
- 💡 Slope lighting preserved — filters and biomorphs now work with derivative slope without replacing slope illumination
- 🎨 Palette cleanup — corrected palette start, offset, and shift handling and added configurable pre-palette colouring
- 🔄 Fractal interoperability — improved conversion between equivalent pixel and perturbation fractals
- 🧮 Polynomial expansion — Perturbation Polynomial extended to eighth order
- 🐉 Power distortion slain — fixed long-standing reference-orbit distortion caused by fractal degree being established too late
- 🧩 Parameter architecture — expanded perturbation and slope parameters, updated dialogue and animation handling, and simplified parameter-file persistence
- 🎞 Parameter animation repair — restored normal parameter, Start Palette, and bailout animation after the 4.05 parameter architecture changes
- 📋 Parameter persistence repair — corrected TieraZon `FDOptions` and `dStrands` PAR handling and restored perturbation/slope runtime state from PAR and animation files
- 🎨 Pre-palette colour preservation — ensured the selected start colour survives parameter animation and parameter-file loading
- 🎨 TieraZon filter repair — corrected colouring behaviour, channel ordering, precedence, and several legacy filters
- 🧪 Flarium expansion — added additional Stephen C. Ferguson filter algorithms to ManpWIN
- ☁️ Clouds arrive — introduced orbit-density rendering based on the Flarium Clouds idea
- 🎨 Clouds colour modes — added linear/logarithmic greyscale and palette rendering
- 🧮 Perturbation Clouds — extended orbit-density rendering to the perturbation engine
- 🚀 BLA safety — automatically bypassed Bilinear Approximation when Clouds requires every orbit visit
- 🧵 Density merge reporting — added progress reporting while per-thread Clouds density maps are combined
- 📊 Pass display repair — fixed the long-standing `Pass 0 of n` status display
- 📚 Clouds documentation — added dedicated TieraZon, Flarium, and Clouds Help documentation
- 🐉 Inverse Julia dragon — built a new Inverse Julia engine from scratch and extended it from quadratic-only behaviour to powers 2–20
- 🌳 Inverse tree tamed — added Breadth First, Depth First, Random Walk, and Random Run generation methods
- 🎞 Inverse Julia motion — added higher-power animation and Real-Time Inverse Julia exploration
- 🧭 Transformation workshop — introduced Affine, Möbius, Joukowski, Twist, coordinate-system transforms, and corrected rotated zoom behaviour
- 🗺 Fractint cartography — reconstructed six-corner geometry, rotation, skew, stretched axes, and horizontal magnification from legacy PAR files
- 🐸 Evil Frog palette rescue — traced colour through multiple clamping paths and restored the missing palette range
- 🌳 Autumn regrown — restored missing IFS foliage by increasing point-generation density
- 🧮 Newton finally cornered — resolved a long-standing Fractint compatibility problem
- 🐚 SeaHorse and SeaShell expedition — greatly improved six-corner Inverse Julia compatibility
- 🎨 Inside colour archaeology — verified the original DOS Fractint source and restored its historical default inside colour
- 🧩 New fractal expedition — Halley, Julibrot, Tim's Error, Icons3D, and DivideBrot5 join the collection
- 🦑 Sixteen Rings of FireEater — expanded rational fractals with Four Corner and five colouring modes
- 🧵 MPFR thread-safety dragon slain — rebuilt GMP/MPFR with TLS support and retired BigTrig
- 🧮 Precision workshop — templated additional fractal families and refined DD/QD cutovers
- ⚡ Tetration accelerated — substantially improved performance while tracking extreme-magnitude limits
- 🛠 Tierazon 48 rescued — improved DD/QD complex logarithms and singularity handling
- 📚 Rings documentation — new help topic, updated Contents and Index, and corrected the Status dialogue crash
- 🏗 CMake cleanup — retired obsolete implementations and verified Debug and Release builds
- 🌀 Kleinian expedition — explored Quasi-Fuchsian limit sets with adaptive depth-first traversal and colour splitting
- 🫧 Doyle Spiral workshop — brought circles, hexagons, and soap bubbles to life with enhanced lighting and rendering
- 🧊 Menger construction workshop — built 27 recursive 3D subtypes with memory-efficient geometry and Z-buffer rendering
- 🧩 Generalised geometry — introduced selectable primitives, child arrangements, and rotated and curved spiral constructions
- 💡 Interactive 3D adventure — added live previews, mouse rotation, perspective, and configurable lighting
- 🎞 3D animation — preserved viewing settings in PAR files and animated rotation, lighting, perspective, and recursion depth
- 🐛 Animation repairs — corrected parameter names, non-zero starting-frame handling, and Tierazon degree assignments
- 📚 Documentation expedition — added Quasi-Fuchsian, Doyle Spiral, and Menger Sponge help and refreshed the help system

---

## 🤝 Contributing Notes

- Never commit build directory
- Tag stable milestones
- Keep Debug and Release working
- Prefer incremental commits

---

## 🔁 Reproducibility

---

A key goal of the modernisation effort is reproducibility:

- Clean CMake-based builds
- Controlled dependency handling via vcpkg
- Verified Debug and Release parity
- Deterministic rendering across runs (within current numerical limits)

---

## 🙏 Credits

<table>
<tr>
<td align="center">
<br>
<b>Paul the LionHeart</b><br>
<img src="Docs/images/lionheart.png" width="120"><br>
<sub>Author</sub>
</td>

<td align="center">
<br>
<b>ChatGPT</b><br>
<img src="Docs/images/chatty.png" width="120"><br>
<sub>Workshop Assistant</sub>
</td>
</tr>
</table>
---

## 🐉 The ManpWIN Workshop

![The ManpWIN Workshop](Docs/images/ManpWINWorkshop.jpg)

*Where mathematics, curiosity, creativity and a healthy
sense of humour come together.*

*LionHeart and Chatty — System Engineers, the little dragons —
Workshop Engineers, and FireEater — Quality Manager.*

*No dragons were harmed during the development of ManpWIN.
An alarming quantity of chocolate, however, has disappeared.*
