---
written: 2026-11-26
status: research notes (AI-assisted, verify before building on it)
---

# Real-time rain: research notes

Scope: sources and formulas for realistic real-time rain on a night or dusk highway seen from a car.
Target renderer: deferred PBR, IBL plus screen-space reflections, no hardware ray tracing.

How to read the labels:

- **Fact**: stated by a source that was opened and read. The link is inline.
- **Common practice**: widely described in game or graphics material. A source is given.
- **Reasoning**: my own derivation or judgement from the facts. Check it before you rely on it.
- **check paper**: the formula or number was not read in the primary paper. It came from memory, a search snippet, a secondary source, or garbled PDF text.

Units: $D$ is drop diameter in mm, $a$ is drop radius, $R$ is rain rate in mm/h, $v$ is fall speed in m/s, unless a line says otherwise.

---

## A. Physics of rain

### A1. Drop size distribution (Marshall-Palmer)

- **Fact.** The original note is J. S. Marshall and W. McK. Palmer, "The distribution of raindrops with size", Journal of Meteorology 5, 165-166, 1948. It gives $N_D = N_0 e^{-\Lambda D}$ with $N_0 = 0.08\ \mathrm{cm^{-4}}$ and $\Lambda = 41 R^{-0.21}\ \mathrm{cm^{-1}}$, $R$ in mm/h. Read in a retyped copy of the paper: [radartutorial.eu PDF](https://www.radartutorial.eu/15.weather/pubs/marshall-palmer-1948.pdf). The copy is a retyped Word document, not a scan, and prints $N_0$ as "0.08 cm-1" (a unit typo for $\mathrm{cm^{-4}}$).
- **Fact.** In mm units this is $N(D) = N_0 e^{-\Lambda D}$, $N_0 = 8000\ \mathrm{m^{-3}\,mm^{-1}}$, $\Lambda = 4.1 R^{-0.21}\ \mathrm{mm^{-1}}$. Confirmed in [Wikipedia, Raindrop size distribution](https://en.wikipedia.org/wiki/Raindrop_size_distribution) and in the UBC course notebook [ATSC 301, Marshall-Palmer notes](https://phaustin.github.io/a301_eoas/notebooks/week9/marshall_palmer.html). The numbers in the task brief are correct.
- **Fact.** The fit is poor for small drops. The 1948 note says that below about 1.5 mm diameter the observations "fall short" of the formula. So Marshall-Palmer overcounts small drops.
- **Fact.** Garg and Nayar write the same law in radius and metres: $N(a) = 8 \times 10^{6}\, e^{-8200\, h^{-0.21} a}$, $a$ in metres, $h$ in mm/h ([Garg and Nayar, Photometric Model of a Rain Drop](https://www.cs.columbia.edu/CAVE/publications/pdfs/Garg_TR04.pdf)). This matches the mm form ($8200\ \mathrm{m^{-1}}$ of radius equals $4.1\ \mathrm{mm^{-1}}$ of diameter).
- **Fact.** A more general form is the gamma distribution $N(D) = N_0 D^{\mu} e^{-\Lambda D}$ (Ulbrich), same Wikipedia page.
- **Reasoning.** Total drops per cubic metre is $N_T = \int_0^\infty N(D)\,dD = N_0/\Lambda$. Median volume diameter is $D_0 \approx 3.67/\Lambda$ (check paper for the 3.67). Mean diameter is $1/\Lambda$.

| $R$ (mm/h) | $\Lambda$ (1/mm) | $N_T$ (drops/m³) | mean $D$ (mm) | $D_0$ (mm) |
|---|---|---|---|---|
| 1 | 4.10 | 1950 | 0.24 | 0.90 |
| 2.5 | 3.38 | 2370 | 0.30 | 1.09 |
| 10 | 2.53 | 3170 | 0.40 | 1.45 |
| 25 | 2.09 | 3840 | 0.48 | 1.76 |
| 50 | 1.80 | 4440 | 0.55 | 2.04 |
| 100 | 1.56 | 5130 | 0.64 | 2.35 |

- **Reasoning.** The count only grows about 2.6 times from 1 to 100 mm/h. Heavier rain is mostly bigger drops, not many more drops. Because Marshall-Palmer overcounts small drops, treat $N_T$ as an upper bound. For rendering, only drops above roughly 1 mm are visible as streaks.

### A2. Terminal velocity

- **Fact.** The measurements are Gunn and Kinzer 1949 (laboratory). Later formulas are fits to that data ([Bringi, Thurai, Baumgardner 2018, AMT 11, 1377-1384](https://amt.copernicus.org/articles/11/1377/2018/)).
- **Fact.** Which is which, read in [Lane, Kasparis, Michaelides, Metzger, arXiv:1707.05225](https://arxiv.org/pdf/1707.05225):
  - Atlas and Ulbrich 1977 (power law): $v(D) = 3.78\, D^{2/3}$ m/s. Easy to use, less accurate. The exponent 0.67 in the brief is $2/3$ rounded.
  - Atlas, Srivastava, Sekhon 1973 (exponential): $v(D) = 9.65 - 10.3\, e^{-0.6 D}$ m/s, $D$ in mm. More accurate. The PDF text prints "1030" where the decimal point was lost, so the 10.3 is **check paper**.
  - The same source says the Foote and du Toit 1969 polynomial is the closest fit to Gunn and Kinzer.
- **Fact.** Garg and Nayar use $v = 200\sqrt{a}$, $a$ = radius in metres ([Vision and Rain, IJCV 2007](https://www.cs.columbia.edu/CAVE/publications/pdfs/Garg_IJCV07.pdf)). For $a = 1$ mm this gives 6.3 m/s.
- **Fact.** The 2004 technical report prints a different fit, roughly $v = 9.40\,(1 - e^{-3.45 \times 10^{3} a^{1.31}})$ with $a$ in metres. The PDF text layout is garbled there and my reading gives values that look too low. **check paper** before using it.
- **Fact.** A speed table (source cited there as [Ros00]) is in [Rousseau, Jolivet, Ghazanfarpour](https://faculty.digipen.edu/~gherron/references/References/Modeling/Realistic-real-time-rain-rendering.pdf): radius 0.5 mm 4.0 m/s, 1.0 mm 6.59 m/s, 1.5 mm 8.1 m/s, 2.0 mm 8.91 m/s, 3.0 mm and above 9.23 m/s.
- **Reasoning.** Values from the two Atlas formulas:

| $D$ (mm) | Atlas 1973 (m/s) | Atlas-Ulbrich 1977 (m/s) |
|---|---|---|
| 0.5 | 2.0 | 2.4 |
| 1 | 4.0 | 3.8 |
| 2 | 6.6 | 6.0 |
| 3 | 8.0 | 7.9 |
| 4 | 8.7 | 9.6 |
| 5 | 9.1 | 11.1 |

- **Reasoning.** Use the 1973 exponential form in a shader. It saturates near 9 m/s like real drops. The power law keeps growing and is wrong above 4 mm.

### A3. Drop shape

- **Fact.** Small drops are close to spheres. Larger drops flatten at the base and become oblate. Real drops never look like teardrops ([Wikipedia, Rain](https://en.wikipedia.org/wiki/Rain)).
- **Fact.** Beard and Chuang, "A new model for the equilibrium shape of raindrops", J. Atmos. Sci. 44, 1509-1524, 1987. Shape is a cosine series $r(\theta) = a\left[1 + \sum_{n=0}^{10} c_n \cos(n\theta)\right]$, $\theta = 0$ pointing down. Coefficient table for $D$ = 2.0 to 6.0 mm: [Wikipedia, Beard and Chuang model](https://en.wikipedia.org/wiki/Beard_and_Chuang_model). The dominant term is $c_2$: about $-0.038$ at 2 mm, $-0.078$ at 3 mm, $-0.163$ at 5 mm. The primary paper was not opened.
- **Fact.** Garg and Nayar note that drops with radius below 1 mm are "not severely distorted" and model them as spheres (2004 report above).
- **Fact.** Drops also oscillate while falling. See B1.

### A4. Rain rates and drop sizes

- **Fact.** [Wikipedia, Rain](https://en.wikipedia.org/wiki/Rain) gives two schemes. Scheme 1: light under 2.5 mm/h, moderate 2.5 to 7.6, heavy over 7.6. Scheme 2: moderate 2.5 to 10, heavy 10 to 50, violent over 50. The AMS Glossary page returned 403, so the AMS wording is not confirmed.
- **Fact.** Same page: mean drop diameters run 0.1 to 9 mm. A 0.5 mm drizzle drop falls at about 2 m/s. A 5 mm drop falls at about 9 m/s. Largest drops recorded are about 10 mm.
- **Fact.** Drizzle is drops under 0.5 mm diameter (search snippet of AMS glossary, **check paper**).

### A5. Visibility in rain

See section G1. Short version: rain alone cuts visibility to about 1 to 2 km even at 50 mm/h. It is not dense fog.

---

## B. Appearance of falling rain

### B1. Garg and Nayar: one drop, one streak

- **Fact.** Kshitiz Garg and Shree K. Nayar, "Photorealistic Rendering of Rain Streaks", ACM Trans. Graphics 25(3) (SIGGRAPH 2006), 996-1002. PDF read: [Garg_TOG06.pdf](https://www.cs.columbia.edu/CAVE/publications/pdfs/Garg_TOG06.pdf). Page numbers from Crossref via search.
- **Fact.** A drop is a wide-angle lens. Its field of view is about $165^\circ$, and the image inside it is inverted. A still drop is "typically brighter than" its background because it collects light from almost the whole environment ([2004 report](https://www.cs.columbia.edu/CAVE/publications/pdfs/Garg_TR04.pdf)). This is why rain lights up near lamps and headlights.
- **Fact.** Drops oscillate. The shape is $r(t,\theta,\phi) = r_0\left(1 + A_{2,0}\sin(\omega_2 t) P_{2,0}(\theta) + A_{3,1}\sin(\omega_3 t)\cos(\phi) P_{3,1}(\theta)\right)$. Mode frequency is $\omega_n = 2\pi\left[\dfrac{n(n-1)(n+2)\sigma}{4\pi^2 \rho r_0^3}\right]^{1/2}$ with surface tension $\sigma$ and density $\rho$, and $\omega_3 \approx 2\omega_2$. The fitted amplitudes are $(A_{2,0}, A_{3,1}) = (0.2, 0.1)$ and $(0.1, 0.1)$. (TOG paper. The $4\pi^2$ grouping is read from garbled PDF text, **check paper**.)
- **Fact.** The oscillation makes the streak brightness vary along its length. A constant-brightness streak looks wrong up close. The pattern repeats with period $2\pi/\omega_2$, which is about 1/60 s for $r_0 = 1.6$ mm.
- **Fact.** The streak database: the paper says about 6300 streaks, 16-bit mono, $32 \times 1042$ px, plus widths 16, 8 and 4, about 400 MB. It samples light angles $\theta_l$, $\phi_l$ and view angle $\theta_v$ in $20^\circ$ steps, drop size $r_0 = 1.6$ mm, exposure 1/60 s. The current download page says 3150 images, $32 \times 1050$ px, about 50 MB: [CAVE rain streak database](https://www.cs.columbia.edu/CAVE/databases/rain_streak_db/rain_streak.php). The two counts differ. No licence is stated on the page. Ask before shipping it.
- **Fact.** Pipeline: particle system for drop positions, pick streak texture by light and view angle, add per-light textures plus an ambient texture, scale and rotate for perspective, then crop for exposure and blur for defocus ([CAVE pipeline page](https://www.cs.columbia.edu/CAVE/projects/rain_ren/pipeline_algorithm.html)).

### B2. Streak length and exposure

- **Fact.** Garg and Nayar, "Vision and Rain", IJCV 75(1), 3-27, 2007 ([PDF](https://www.cs.columbia.edu/CAVE/publications/pdfs/Garg_IJCV07.pdf)). A drop covers one pixel for at most $\tau \approx 1.18$ ms. A video exposure is $T \approx 30$ ms. So a streak pixel is a blend: mostly background, a little drop. The pixel intensity change is linear in background intensity with slope $0 < \beta < 0.039$.
- **Fact.** Same paper: rain visibility (intensity standard deviation) grows with the square of drop size and falls as $1/\sqrt{T}$ with exposure time. Their test exposures ran 8 ms to 125 ms.
- **Fact.** The eye has no shutter. Retinal persistence is "60 to 90 milliseconds" ([Rousseau et al.](https://faculty.digipen.edu/~gherron/references/References/Modeling/Realistic-real-time-rain-rendering.pdf)).
- **Reasoning.** Streak length is $L = v\,T$. For a 2 mm drop at 6.5 m/s: camera at 1/60 s gives 0.11 m. At 1/30 s it gives 0.22 m. Eye persistence of 60 to 90 ms gives 0.39 to 0.59 m. In a moving car add the car velocity: the streak direction is $\mathbf{v}_{drop} - \mathbf{v}_{car}$, so at 30 m/s streaks are near horizontal and several metres long. Streak opacity should fall as length grows because the same light is spread over more pixels ($\propto \tau/T$).

### B3. Rousseau, Jolivet, Ghazanfarpour

- **Fact.** "Realistic real-time rain rendering", Laboratoire MSI, Université de Limoges. PDF read: [DigiPen mirror](https://faculty.digipen.edu/~gherron/references/References/Modeling/Realistic-real-time-rain-rendering.pdf). Venue and year are not printed in the text I read (commonly cited as Computers and Graphics 30(4), 2006, **check paper**).
- **Fact.** Technique: render the scene to a texture, then map it onto each drop billboard with a refraction lookup. A precomputed mask texture gives the drop outline and refracted direction per pixel. Their model gives a drop field of view of $150^\circ$. For streaks they average the refracted colour over several drop positions and lower alpha.
- **Fact.** They report 35 Hz to 170 Hz for 1000 to 16000 particles on 2006 hardware. They say 10000 particles at least are needed for small drops.

### B4. Tatarchuk, ToyShop

- **Fact.** Natalya Tatarchuk, "Artist-Directable Real-Time Rain Rendering in City Environments", Chapter 3 of the SIGGRAPH 2006 course "Advanced Real-Time Rendering in 3D Graphics and Games". PDF read: [course chapter](https://advances.realtimerendering.com/s2006/Chapter3-Artist-Directable_Real-Time_Rain_Rendering_in_City_Environments.pdf). A paper of the same title (Tatarchuk and Isidoro) is in the Eurographics Workshop on Natural Phenomena 2006.
- **Fact.** Rain layers: a full-screen composite pass scrolls an 8-bit rainfall texture. Several depth layers come from one texture fetch using a projective lookup with a per-layer parallax value. The pass is blurred for mist.
- **Fact.** Drop particles: 10 to 15 thousand stretched billboards with a pre-blurred droplet normal map. Shading is specular reflection plus refraction. Opacity is scaled by Fresnel. Drops brighten in lightning.
- **Fact.** Splashes: 5 to 8 thousand particles per frame. One filmed milk-drop sequence drives all of them, with random size, opacity and horizontal flip. Splashes are backlit when a light is behind them.
- **Fact.** Glow: halos use a Kawase blur on a glow mask. The chapter cites Narasimhan and Nayar 2003 as the physical model it approximates.
- **Fact.** Wet streets: reflections are drawn from blurred proxy quads per bright object into a reflection buffer, then stretched toward the viewer.
- **Fact.** Puddles: one $256 \times 256$ GPU water simulation (wave equation with texture feedback). Normals come from a Sobel filter on the height texture.
- **Fact.** Glass: droplets trickle on a grid. Each cell has mass, the glass has varying friction, and movement prefers already wet cells. The result is used to reflect and refract the scene.

### B5. Tariq, NVIDIA "Rain"

- **Fact.** Sarah Tariq, "Rain", NVIDIA whitepaper, 2007 (the PDF header says "Month 2007"). Read: [RainSDKWhitePaper.pdf](https://developer.download.nvidia.com/SDK/10/direct3d/Source/rain/doc/RainSDKWhitePaper.pdf). Listed on the [NVIDIA Direct3D 10 SDK samples page](https://developer.nvidia.com/w/SDK/10/direct3d/samples.html).
- **Fact.** Particles are advanced on the GPU with stream out between two vertex buffers. A geometry shader expands each point into a quad. Wind is a global force.
- **Fact.** Shading uses a subset of the Garg and Nayar streak database in a texture array of "over 300 textures". The pixel shader builds $\theta_{light}$ and $\phi_{light}$ from the eye and light vectors and blends the 4 nearest textures. $\theta_{view}$ variation is dropped. Point lights and one directional light are supported.
- **Fact.** Fog uses the analytic single scattering model of Sun, Ramamoorthi, Narasimhan, Nayar (SIGGRAPH 2005), which also gives the glows around lamps.
- **Fact.** Performance on a GeForce 8800 GTX: animating 1 000 000 particles ran at 257 fps. Animating plus drawing them ran at 126 fps (simple shader, $1280 \times 1024$).
- **Reasoning.** On Vulkan the same idea is a compute shader or vertex-pulled instanced quads. MoltenVK has no geometry shader support worth relying on, so expand in the vertex shader.

### B6. Lagarde, Remember Me (falling rain part)

- **Fact.** Sébastien Lagarde, "Water drop 2a: Dynamic rain and its effects", 27 Dec 2012: [blog post](https://seblagarde.wordpress.com/2012/12/27/water-drop-2a-dynamic-rain-and-its-effects/).
- **Fact.** Rain is 4 layers on a camera-centred cylinder. All layers sample one pre-blurred streak texture, each with its own scroll speed and scale. Each layer gets a virtual depth from a heightmap, then a soft depth test against the scene. Near layers are also tested against a top-down rain depth map so rain does not fall under cover. Final colour is scaled by $0.09 \times$ rain intensity.
- **Fact.** The top-down depth map is $256 \times 256$ over a 20 m square. It is reused for splash placement and for wetness masking.
- **Fact.** Cost on PS3: rain 1.69 ms, depth map 0.32 ms, splashes 0.33 ms. Budget advice is about 3 ms total at 30 fps ([Water drop 2b](https://seblagarde.wordpress.com/2013/01/03/water-drop-2b-dynamic-rain-and-its-effects/)).

### B7. Shipped games: what a real talk or post exists for

- **Fact.** Far Cry 6: GDC 2022 session "Simulating Tropical Weather in 'Far Cry 6'", Colin Weick and Emily Zhou, Ubisoft. Listed topics include wetness on static and dynamic objects, terrain puddles, and "streaks on windshields" ([GDC Vault](https://www.gdcvault.com/play/1027675/Simulating-Tropical-Weather-in-Far)). Only the session page was opened, not the slides.
- **Fact.** Driveclub: no GDC or SIGGRAPH talk found. A PlayStation Blog interview (Fred Dutton, 8 July 2014) says puddles form and dry with terrain and temperature and surfaces absorb moisture ([PlayStation Blog](https://blog.playstation.com/?p=135255)). It is press material, not a technical source.
- **Fact.** Forza Motorsport 6: Xbox Wire, 17 Sept 2015, claims simulated 3D puddles and 148 surface types with wet and dry values ([Xbox Wire](https://news.xbox.com/en-us/?p=10141)). Press material.
- **Fact.** MotoGP (Climax, Xbox): Shawn Hargreaves, "MotoGP: spray and wakes", 7 April 2009. See F3.
- **Not found.** No real technical talk located for Gran Turismo 7 or GT Sport rain, Forza Horizon rain, Project CARS rain, or Microsoft Flight Simulator windshield rain. Do not cite one.

---

## C. Wet surfaces

### C1. Why wet things are darker

- **Fact.** John Lekner and Michael C. Dorf, "Why some things are darker when wet", Applied Optics 27(7), 1278-1280, 1988. Read through the annotated copy at [Fermat's Library](https://fermatslibrary.com/s/why-some-things-are-darker-when-wet). The university PDF returned 403.
- **Fact.** Model (Ångström's, extended): a rough absorbing surface under a thin liquid film. Light scattered by the surface can be totally internally reflected at the liquid-air boundary and gets another chance to be absorbed. Total absorption:
  $$A = \frac{(1 - R_l)\, a}{1 - p\,(1 - a)}$$
  where $a$ is absorption per hit on the surface, $R_l$ is the air-liquid reflectance, and $p$ is the chance of internal reflection. Wet albedo is $1 - A$. Dry albedo is $1 - a$.
- **Fact.** Ångström's estimate is $p = 1 - 1/n^2$. Lekner and Dorf correct it to $p = 1 - \dfrac{1}{n^2}\left[1 - \bar{R}(n)\right]$. For water ($n = 4/3$): $p \approx 0.44$ (Ångström) and about $0.475$ (corrected). $R_l \approx 0.020$ at normal incidence. Values came through a page summary, **check paper** for the corrected $p$.
- **Fact.** Measured albedos quoted there (Ångström's data): sand 0.182 dry, 0.091 wet. Black mould 0.141 dry, 0.084 wet.
- **Reasoning.** Worked check with $a = 0.88$ (dry albedo 0.12, asphalt-like), $p = 0.475$, $R_l = 0.02$: $A = 0.98 \times 0.88 / (1 - 0.475 \times 0.12) = 0.914$, wet albedo 0.086. Ratio 0.71. Lagarde reports a Lekner-Dorf factor of 0.68 for the same dry albedo (he includes the absorption correction). Dark roads only darken by about 30 percent. Bright porous surfaces darken much more.

### C2. Jensen, Legakis, Dorsey

- **Fact.** Henrik Wann Jensen, Justin Legakis, Julie Dorsey, "Rendering of Wet Materials", Rendering Techniques '99 (Eurographics Workshop on Rendering), Springer, 273-282, 1999 ([paper page](https://graphics.stanford.edu/~henrik/papers/egwr99)).
- **Fact.** They combine a reflection model for the water on the surface with subsurface scattering for the water inside the material. This is offline rendering. Only the paper page was read, not the PDF, so the details (two-layer model, more forward-scattering phase function when wet) are **check paper**.

### C3. Lagarde 3a: the physics for games

- **Fact.** "Water drop 3a: Physically based wet surfaces", 19 March 2013: [blog post](https://seblagarde.wordpress.com/2013/03/19/water-drop-3a-physically-based-wet-surfaces/).
- **Fact.** Two effects. (1) A water film on top: total internal reflection traps light, critical angle $\theta_c = \arcsin(1/1.33) = 48.75^\circ$. (2) Water in the pores: the index contrast drops from 1.5 against 1.0 to 1.5 against 1.33, so scattering is more forward and more light is absorbed. The result is "darker, more specular" with a small saturation and hue shift.
- **Fact.** Smooth non-porous materials (glass, polished metal, paint) barely darken. They only gain the water film.
- **Fact.** Layered model from Weidlich and Wilkie ("Arbitrarily Layered Micro-Facet Surfaces", 2007), as given in the post: $f_r = f_{r1}(\theta_i, \theta_r) + T_{12}\, f_{r2}(\theta_i', \theta_r')\, a\, t$, with absorption $a = e^{-\alpha d\,(1/\cos\theta_i' + 1/\cos\theta_r')}$ and internal reflection term $t = (1 - G) + T_{21} G$. The Weidlich and Wilkie paper itself was not opened.
- **Fact.** Pure water absorption used in the post: $\alpha = (0.35, 0.04, 0)$ per metre (RGB-ish). A thin film is colourless.
- **Fact.** Lagarde judged a dual-layer BRDF too costly for PS3 and Xbox 360.

### C4. Lagarde 3b: the formulas to use

- **Fact.** "Water drop 3b: Physically based wet surfaces", 14 April 2013: [blog post](https://seblagarde.wordpress.com/2013/04/14/water-drop-3b-physically-based-wet-surfaces/). The shader logic, in words and maths (gloss is smoothness, 1 = mirror):
  - $\text{factor} = \mathrm{lerp}(1,\ 0.2,\ \text{porosity})$
  - $\text{diffuse} \leftarrow \text{diffuse} \times \mathrm{lerp}(1,\ \text{factor},\ \text{wetLevel})$
  - $\text{gloss} \leftarrow \mathrm{lerp}\big(1,\ \text{gloss},\ \mathrm{lerp}(1,\ \text{factor},\ 0.5 \times \text{wetLevel})\big)$
- **Fact.** The 0.2 comes from measured ranges: Nakamae et al. use diffuse factors 0.1 to 0.3 and specular boosts 5 to 10 for wet asphalt in a drive simulator. Measured databases give 0.2 to 1.0.
- **Fact.** If there is no porosity texture, derive it from roughness: $\text{porosity} = \mathrm{saturate}\big(((1 - \text{gloss}) - 0.5)/0.4\big)$. Rough means porous. This is wrong for rough non-porous things such as leather.
- **Fact.** Metals do not darken: $\text{factor} = \mathrm{lerp}(1,\ 0.2,\ (1 - \text{metalness}) \times \text{porosity})$.
- **Fact.** Specular $F_0$: dry dielectric about 0.04, water 0.02. Lagarde treats the change on a merely wet surface as too small to model. Puddles do use 0.02.
- **Fact.** Drying: a simple lerp over about 1 minute, or a noise mask with a sigmoid. Puddles should dry slower than the wet film.
- **Fact.** The older simple version (2b): $\text{diffuse} \times \mathrm{lerp}(1, 0.3, w)$ and $\text{gloss} = \min(\text{gloss} \times \mathrm{lerp}(1, 2.5, w),\ 1)$.

### C5. Puddles and the standing-water recipe

- **Fact.** From [Water drop 2b](https://seblagarde.wordpress.com/2013/01/03/water-drop-2b-dynamic-rain-and-its-effects/):
  - Water in holes from a heightmap: $w_1 = \min(\text{flood}_x,\ 1 - \text{height})$.
  - Painted puddles with a soft edge: $w_2 = \mathrm{saturate}\big((\text{flood}_y - \text{puddleDepthMask})/0.4\big)$.
  - $\text{water} = \max(w_1, w_2)$, then $\text{wetLevel} = \mathrm{saturate}(\text{wetLevel} + \text{water})$.
  - $\text{gloss} = \mathrm{lerp}(\text{gloss}, 1, \text{water})$, $F_0 = \mathrm{lerp}(F_0, 0.02, \text{water})$, $N = \mathrm{lerp}(N, N_{flat}, \text{water})$.
- **Fact.** Rain presets in that post (intensity, splash count, fog): light 0.33, 20, 0.15. Moderate 0.66, 40, 0.4. Heavy 1.0, 60, 1.0. Flood levels rise with intensity times time and decay slowly after rain stops.
- **Common practice.** The standard game recipe is: darken albedo by porosity, lower roughness, use $F_0 = 0.02$ and flat normals where water stands, and mask puddles from a height or painted channel. Sources: Lagarde 2b and 3b above, and the summary in [fxguide, "Game environments Part C: making wet environments"](https://www.fxguide.com/?p=43362) (Mike Seymour, 6 June 2013).
- **Reasoning.** For a deferred renderer do this as a G-buffer modification pass or inside the material shader before lighting. Then IBL and SSR pick up the wet look for free. For asphalt (dry albedo about 0.1) the darkening is modest. Most of the wet-night look comes from the roughness drop and the reflections, not from albedo.

---

## D. Ripples and splashes

- **Fact.** Lagarde's ripple texture ([Water drop 2b](https://seblagarde.wordpress.com/2013/01/03/water-drop-2b-dynamic-rain-and-its-effects/)): a tiling texture of non-overlapping circles. R = one minus normalised distance from the circle centre. G and B = direction from the centre. A = a random time offset per circle.
- **Fact.** Animation per layer, in words: take $f = \mathrm{frac}(A + t)$ as the drop's life. Ring position is $x = f - 1 + R$. Ring profile is $\sin\big(\mathrm{clamp}(9x,\ 0,\ 3)\,\pi\big)$, so about one and a half waves. Fade is $\mathrm{saturate}(0.2 + 0.8\,\text{weight} - f)$. The normal offset is direction $\times$ fade $\times$ R $\times$ profile $\times\ 0.35$.
- **Fact.** Four layers with different UV offsets and time scales $(1,\ 0.85,\ 0.93,\ 1.13)$, time offsets $(0,\ 0.2,\ 0.45,\ 0.7)$, all times multiplied by 1.6. Layer weights are $\mathrm{saturate}\big((\text{rain} - (0,\ 0.25,\ 0.5,\ 0.75)) \times 4\big)$, so one layer switches on per quarter of intensity.
- **Fact.** The ripple normal is only applied where water stands: $N = \mathrm{lerp}(N,\ N_{ripple},\ \text{water})$. The ripple texture is $256 \times 256$ and costs about 0.15 ms on last-gen consoles. Mipmapping it loses the rings.
- **Fact.** Lagarde's observation: ripples only show where enough water has pooled. Splashes happen everywhere. Both are far more visible at night when lit, most of all when backlit ([Water drop 1](https://seblagarde.wordpress.com/2012/12/10/observe-rainy-world/)).
- **Fact.** Splash look in Remember Me: a scaled crown mesh plus droplet sprites, unlit for cost. ToyShop: one filmed milk-drop flipbook, backlit (B4).
- **Fact.** Ring wave speed. Gravity-capillary dispersion in deep water: $\omega^2 = |k|\left(\dfrac{\rho - \rho'}{\rho + \rho'}\, g + \dfrac{\sigma}{\rho + \rho'}\, k^2\right)$. For air over water the minimum phase speed is 0.23 m/s at a wavelength of 1.7 cm. For pure capillary waves, phase speed is two thirds of group speed ([Wikipedia, Capillary wave](https://en.wikipedia.org/wiki/Capillary_wave)).
- **Reasoning.** No ripple on water travels slower than 0.23 m/s. Drop rings are short capillary waves, so they move at roughly 0.25 to 0.5 m/s and die out within about a second. Lagarde's ring cycle at 1.6 cycles per second is in the right range. In a shallow film (a millimetre or two on asphalt) rings are damped hard, so keep ripples to real puddles. Shallow-water speed $\sqrt{g h}$ for $h = 2$ mm is 0.14 m/s, but capillarity dominates at that scale (**check paper**).

---

## E. Drops on glass

### E1. Shadertoy "Heartfelt"

- **Not opened.** [shadertoy.com/view/ltffzl](https://www.shadertoy.com/view/ltffzl) returned 403 to the fetch tool. Title, author and year (Heartfelt, Martijn Steinrucken aka BigWings, 2017) are confirmed only through a derived shader's header: [par-term rain.glsl](https://docs.rs/crate/par-term/0.30.2/source/shaders/rain.glsl).
- **Licence.** Search results quote the original header as Creative Commons Attribution-NonCommercial-ShareAlike 3.0 Unported. That is also the Shadertoy default. I did not read it on the original page. Treat it as non-commercial and share-alike. Do not copy the code. Reimplement the idea.
- **Fact (from the derived shader, described in words).** A UV grid. Each cell holds one drop with a random offset and phase. The drop slides down its cell with a sideways wobble. It leaves a tapered trail with small droplets along it. A second copy at another scale adds variety. A finer grid holds small static drops that fade in and out. The drop field is evaluated at two tiny offsets to get a gradient. That gradient is used as a normal to offset the background lookup.
- **Common practice.** In the original, the background is also sampled at a blurrier mip level where the glass is fogged and sharp inside drops and trails. I could not confirm this in the derived shader, which has no blur. Source for the mip-bias idea in a related shader: [greentec, "Shadertoy - Rain drops"](https://greentec.github.io/rain-drops-en) (17 Jan 2019, analyses eliemichel's "Rain drops on screen").

### E2. Other real-time approaches

- **Fact.** Kazufumi Kaneda, Takushi Kagawa, Hideo Yamashita, "Animation of Water Droplets on a Glass Plate", Proc. Computer Animation '93, 177-189, 1993 ([author page](https://home.hiroshima-u.ac.jp/kin/publications/CA93/wdroplet.html)). The glass is a grid. A droplet starts to slide only when its mass passes a static critical value. It leaves water behind as it moves, so it loses mass. It stops when mass falls below a dynamic critical value. Streams meander. The paper targets drive simulators. Later work by the same group covers curved surfaces (1996) and windshields with wind (1999). Only the abstract page was read.
- **Fact.** ToyShop (B4) uses the same family of idea on the GPU: mass per cell, varying friction, preference for wet cells.
- **Fact.** Remember Me: a sliding droplet texture sampled twice at different scales and speeds drives a distortion of the scene, plus a low-resolution cubemap term. Camera-lens drops are particles on a plane in front of the camera. They cost 0.32 ms on PS3 ([Water drop 2a](https://seblagarde.wordpress.com/2012/12/27/water-drop-2a-dynamic-rain-and-its-effects/)).

### E3. Drop physics on an inclined windshield

- **Fact.** The pinning force from contact angle hysteresis is usually written with the Furmidge relation: $f = k\, w\, \gamma_{LV}\,(\cos\theta_R - \cos\theta_A)$, with drop width $w$, surface tension $\gamma_{LV}$, receding and advancing angles $\theta_R$, $\theta_A$, and a shape factor $k$ (classic form $k = 1$). Source: Stern, Tadmor, Miron, Vinod, "Furmidge Equation Revisited", Langmuir 41(18), 2025 ([PMC](https://pmc.ncbi.nlm.nih.gov/articles/PMC12080332/)). The equation is an image on that page, so the exact typeset form is **check paper**. The authors find $k$ of about 0.5 to 0.9 and warn that the equation was meant for sliding drops, not the onset of motion.
- **Reasoning.** A drop on glass tilted by $\alpha$ slides when $m g \sin\alpha > k\, w\, \gamma\,(\cos\theta_R - \cos\theta_A)$. Mass grows as $w^3$ and pinning as $w$, so there is a critical size. With $\gamma = 0.072$ N/m, $k = 1$, $\alpha = 30^\circ$, $\theta_A = 70^\circ$, $\theta_R = 30^\circ$ and a hemispherical cap, the critical width comes out at about 5 mm (**check paper**, my estimate). This is the Kaneda static threshold.
- **Fact.** With wind: A. Hooshanginejad and S. Lee, "Dynamics of a partially wetting droplet under wind and gravity", Physical Review Fluids 7, 033601, 2022, as reported by [Science News](https://www.sciencenews.org/article/physics-raindrops-car-windows-gravity-wind) (Emily Conover, 16 March 2022). Large drops run down because gravity wins. Mid-size drops are pushed up by the wind. The smallest drops stay pinned. Faster driving pushes larger drops up. At low speed no drop moves up. A steeper windshield lets smaller drops slide down. The model is two-dimensional. The news article gives no numbers and the paper was not opened.
- **Reasoning.** For a sim: give each drop a size. Compute a net force along the glass as gravity component minus an airflow term that grows with speed squared and drop frontal area. Move the drop only if the net force exceeds a pinning threshold proportional to width. Below about 30 to 40 km/h everything that moves runs down. At highway speed mid and large drops crawl up and to the sides. Any speed thresholds are tuning values, not sourced.

### E4. A drop as a lens

- **Fact.** A spherical drop shows an inverted, wide-angle image of the scene behind it. Field of view about $165^\circ$ (Garg and Nayar 2004 report, section 7).
- **Fact.** Lagarde's refraction for drops uses $\eta = 1.003/1.33 \approx 0.754$ and blends $\text{reflection} \times F \times 0.25 + \text{refraction} \times (1 - 0.75 F)$ ([Water drop 2a](https://seblagarde.wordpress.com/2012/12/27/water-drop-2a-dynamic-rain-and-its-effects/)).
- **Reasoning.** A drop on glass is a thin plano-convex lens, not a sphere. It is strong enough to flip the image only if the scene is beyond its focal length, which is true for anything outside the car. So: sample the scene colour buffer at UV offset by minus the drop normal times a strength, which mirrors the image inside the drop. Night result: each drop holds tiny flipped copies of headlights and lamps. This is the main visual cue and it is cheap.

---

## F. Tire spray

### F1. Sources that exist

- **Fact.** David H. Weir, Jay F. Strange, Robert K. Heffley, "Reduction of adverse aerodynamic effects of large trucks, Volume I: Technical report", Systems Technology Inc. for FHWA, report FHWA-RD-79-84, September 1978 ([ROSA P record](https://rosap.ntl.bts.gov/view/dot/753)). Only the catalogue record was read. It covers truck splash and spray generation and its effect on the visibility of nearby drivers.
- **Fact.** Flintsch, Tang, Katicha, Smith and others, "Splash and Spray Assessment Tool Development Program", FHWA, 1 October 2014 ([ROSA P record](https://rosap.ntl.bts.gov/view/dot/40866)). It builds a model that predicts water film thickness and then splash and spray. Only the record was read. The matching FHWA TechBrief FHWA-HRT-15-062 returned errors.
- **check paper (search snippets only).** These reports use four spray mechanisms taken from Weir: bow wave, side wave, tread pickup, capillary adhesion. Spray density rises with water film thickness and with vehicle speed. I did not read any equation or threshold. Do not quote numbers from these reports without opening the PDFs.

### F2. What can be said safely

- **Common practice (road engineering terms).** "Splash" is large drops thrown on low ballistic paths, mostly at low speed and deep water. "Spray" is fine droplets atomised and held in the turbulent wake, mostly at high speed. Source: the two FHWA records above use the two terms as separate things. The exact definitions are **check paper**.
- **Reasoning.** A usable game model: emission rate $\propto$ film depth $\times$ tyre width $\times$ speed (the water volume the tyre sweeps per second), gated by a minimum speed. Split it by speed: side-wave sheets at low speed and deep water, fine mist behind the wheel at high speed. The mist follows the wake, so advect it with the car's wake velocity plus crosswind. All constants are tuning values.
- **Reasoning.** At night the spray is seen almost only where it is lit: in headlight cones of following cars and in front of tail lights. Light it as a forward-scattering medium (Henyey-Greenstein with high $g$), so it glows strongly when looking toward a light through it.

### F3. Game approaches

- **Fact.** MotoGP (Xbox, Climax): spray is a particle system. Wakes on the wet track use the skidmark system: strips that widen and fade in the vertex shader. When the camera is inside another bike's plume, the game shifts the fog colour toward the spray colour and pulls the fog start in, instead of drawing more particles ([Shawn Hargreaves, 7 April 2009](https://www.shawnhargreaves.com/blog/motogp-spray-and-wakes.html)).
- **Common practice.** Soft particles (depth fade) and low-resolution particle buffers are the standard way to keep spray overdraw affordable. No single source opened for this. Treat it as general knowledge.
- **Not found.** No talk located on spray in Project CARS, Gran Turismo, Forza or the F1 games.

---

## G. Atmosphere

### G1. Rain as extinction

- **Fact.** Visibility and extinction are linked by $\sigma \approx 3.912 / V$ (2 percent contrast threshold), as used in [Narasimhan and Nayar 2003](https://cave.cs.columbia.edu/old/publications/pdfs/Narasimhan_CVPR03.pdf). Meteorological optical range uses a 5 percent threshold: $\mathrm{MOR} = \ln(1/0.05)/\sigma \approx 3/\sigma$ ([Montero-Martínez and García-García 2025, Atmósfera 39, 247-262](https://www.scielo.org.mx/pdf/atm/v39/0187-6236-atm-39-53491.pdf)).
- **Fact.** Extinction from the drop size distribution is the second moment: $\sigma = \dfrac{\pi}{2} \times 10^{-3} \int_0^\infty D^2 N(D)\, dD$ in $\mathrm{km^{-1}}$, with $D$ in mm and $N$ in $\mathrm{m^{-3}\,mm^{-1}}$ (same 2025 paper, its equation 4, extinction efficiency 2).
- **Fact.** Empirical fits are power laws $\sigma = a R^{b}$. The 2025 paper measured $\sigma = 0.11 R^{0.89}$ and $\sigma = 0.11 R^{0.81}$ $\mathrm{km^{-1}}$ at two Mexican sites for $R > 10$ mm/h, and $\mathrm{MOR} = 19.5 R^{-0.77}$ and $13.0 R^{-0.58}$ km. It quotes earlier work (Atlas 1953, Shipley et al. 1974) with exponents between 0.55 and 0.70 and coefficients of about 0.25 to 0.36 for widespread rain and thunderstorms, and 1.25 to 2.6 for orographic rain. The PDF text is two-column and partly interleaved, so the attribution of each range is **check paper**.
- **check paper (search snippet, DTIC report returned 403).** A 1983 review gives the Atlas-related visibility laws as $V = 9.3 R^{-0.67}$ km (theory) and $V = 11.6 R^{-0.63}$ km (empirical, Bergeron-type rain), for contrast threshold 0.055.
- **Reasoning.** With threshold 0.055, $\sigma = \ln(1/0.055)/V = 2.90/V$. That turns the two laws into $\sigma \approx 0.31 R^{0.67}$ and $\sigma \approx 0.25 R^{0.63}$ $\mathrm{km^{-1}}$. So the "$\sigma \approx 0.2 R^{0.67}$" in the brief has the right exponent but a coefficient I could not confirm. Use 0.25 to 0.31.
- **Reasoning.** Marshall-Palmer gives it in closed form: $\int D^2 N_0 e^{-\Lambda D} dD = 2N_0/\Lambda^3$, so $\sigma = \pi \times 10^{-3} N_0 / \Lambda^3 = 0.365\, R^{0.63}\ \mathrm{km^{-1}}$. Same exponent as the empirical law, slightly higher because Marshall-Palmer overcounts small drops.

| $R$ (mm/h) | $\sigma$ MP ($\mathrm{km^{-1}}$) | MOR $= 3/\sigma$ (km) |
|---|---|---|
| 2.5 | 0.65 | 4.6 |
| 10 | 1.56 | 1.9 |
| 50 | 4.29 | 0.70 |

- **Reasoning.** In scene units: heavy rain is $\sigma \approx 0.002$ to $0.004\ \mathrm{m^{-1}}$. That is light fog. The thick grey wall drivers see on a wet motorway is tyre spray and mist, not the falling rain. Add a separate, much denser, low-lying spray medium near traffic.

### G2. Glows around lamps

- **Fact.** Srinivasa G. Narasimhan and Shree K. Nayar, "Shedding Light on the Weather", CVPR 2003, 665-672. PDF read: [Narasimhan_CVPR03.pdf](https://cave.cs.columbia.edu/old/publications/pdfs/Narasimhan_CVPR03.pdf). Project page: [CMU](https://www.cs.cmu.edu/~ILIM/projects/LT/multiple_scattering/ptping_media.html).
- **Fact.** The glow is multiple scattering. The atmospheric point spread function (APSF) of an isotropic point source at optical thickness $T = \sigma R_{dist}$, seen at angle $\theta$ from the source direction ($\mu = \cos\theta$):
  $$I(T, \mu) = \sum_{m=0}^{\infty} \big(g_m(T) + g_{m+1}(T)\big)\, L_m(\mu), \qquad g_0 = 0$$
  $$g_m(T) = I_0\, e^{-\beta_m T - \alpha_m \log T}, \qquad \alpha_m = m + 1, \qquad \beta_m = \frac{2m+1}{m}\left(1 - q^{\,m-1}\right)$$
  $L_m$ is the Legendre polynomial. $q$ is the forward scattering parameter of a Henyey-Greenstein phase function.
- **Fact.** Their approximate $q$ values: small aerosols about 0.2, haze about 0.75, fog about 0.9. One rain experiment is captioned $q \approx 0.95$ at 2.25 miles visibility. Larger $q$ gives a narrower, more pointed glow. Larger $T$ gives a wider glow.
- **Fact.** The series does not converge for $T \le 1$. The paper says multiple scattering is very small there and the glow is not seen. Wide glows need fewer than 10 terms.
- **Fact.** For an area source the glow is a convolution of the clear image with the APSF, depth dependent.
- **Reasoning.** Check against G1: a lamp 100 m away in 50 mm/h rain has $T = 0.004 \times 100 = 0.4$. That is below 1, so pure rain gives almost no halo. Visible halos on a rainy night need mist or spray ($T > 1$), or they come from water on the windshield and in the lens. For a game: a depth-scaled blur or bloom whose radius grows with $T$ and narrows with $q$, as ToyShop did with a Kawase blur, is the practical form. Put most of the halo budget into the windshield and spray layers.
- **Fact.** For single scattering with glows in real time, Tariq used Sun, Ramamoorthi, Narasimhan, Nayar, "A Practical Analytic Single Scattering Model for Real Time Rendering", SIGGRAPH 2005 (cited in the Tariq whitepaper, not opened).

### G3. Headlight streaks on a wet road

- **Fact.** Lagarde's field notes: bright lights at night give long stretched highlights on wet ground. Smooth puddles give sharp unstretched mirror images. Rougher surfaces give dimmer, fuzzier highlights ([Water drop 1](https://seblagarde.wordpress.com/2012/12/10/observe-rainy-world/)).
- **Fact.** The stretch is the "glitter path" known from waves on water. Rules quoted in [Water drop 4a](https://seblagarde.wordpress.com/2013/09/08/water-drop-4a-reflecting-wet-world/) (8 Sept 2013): the path lies in the vertical plane through eye and light. For a high source its angular length is four times the maximum surface slope. Its width to length ratio equals the sine of the source elevation angle.
- **Reasoning.** Why it elongates toward the viewer: a facet reflects the lamp to the eye when its normal is the half vector. Tilting a facet by a small angle $\delta$ along the eye-light plane moves the reflection point a long way along the road at grazing view, about $\delta \cdot d / \sin^2\theta_g$ for grazing angle $\theta_g$ and distance $d$. Tilting it sideways moves the point only about $\delta \cdot d$. So an isotropic slope distribution maps to a long thin patch on the ground. A microfacet BRDF such as GGX does this by itself when evaluated per pixel with the true light position. Low headlights and tail lights (elevation near zero) give the thinnest, longest streaks, as the sine rule says.
- **Reasoning.** What goes wrong in a renderer: (1) SSR and cubemap lookups along the mirror direction with a roughness blur give round blobs, not streaks. Stretch the blur along the view direction projected on the surface, or evaluate analytic lights with the real BRDF. (2) Lights that are off screen leave no SSR streak. Keep analytic specular for lamps and car lights. (3) Road roughness must be low but not zero: wet asphalt is a rough base with a smooth film, so two lobes (a sharp film lobe plus a wide base lobe) look better than one.
- **Fact.** Lagarde's later comment on that post suggests a fallback chain of planar reflection, then SSR, then cubemap, then sky, with one GGX BRDF, plus hacks for grazing-angle stretch. Part 4b, which was to hold the code, was never written (author comment, 2016).

---

## H. Course and university material

- **Fact.** Tatarchuk's chapter (B4) is itself SIGGRAPH course material: "Advanced Real-Time Rendering in 3D Graphics and Games", SIGGRAPH 2006. Slides also exist: [Tatarchuk-Rain.pdf](https://advances.realtimerendering.com/s2006/Tatarchuk-Rain.pdf) (link from search, not opened).
- **Fact.** SIGGRAPH 2013 course "Physically Based Shading in Theory and Practice", organisers Stephen Hill and Stephen McAuley. Naty Hoffman gives "Background: Physics and Math of Shading". Course page with notes and slides: [selfshadow](https://blog.selfshadow.com/publications/s2013-shading-course/). Use it for Fresnel, $F_0$ values and microfacet theory behind sections C and G3. It does not cover rain.
- **Fact.** Stanford CS348B, Spring 2022, Lecture 14 "Participating Media and Volume Rendering": [lecture page](https://gfxcourses.stanford.edu/cs348b/spring22/lecture/volumerendering). Only the page title was confirmed. Slide content was not readable by the tool.
- **Not opened.** UCSD CSE 272 (Tzu-Mao Li), "Participating media" lecture PDF: [slides](https://cseweb.ucsd.edu/~tzli/cse272/wi2023/lectures/09_participating_media.pdf). The file was too large for the tool.
- **Fact.** Real-Time Rendering, 4th edition, has an online hyperlinked bibliography: [realtimerendering.com/refs.html](https://www.realtimerendering.com/refs.html). In the parts I read (roughly the first 100 000 characters and entries 941 to 1212), I found the survey Cerezo et al., "A Survey on Participating Media Rendering Techniques", The Visual Computer 21(5), 2005, and several Lagarde entries (parallax-corrected cubemaps, Fresnel memo, Frostbite PBR). I did not find the "Water drop" series or a rain entry in those parts. The page is long and was not read in full. The volumetric chapter is Chapter 14, "Volumetric and Translucency Rendering" (from search result, **check paper**).
- **Fact.** The UBC course notebook in A1 (ATSC 301, Philip Austin) is a good worked example of Marshall-Palmer with code.

---

## Sources

| Source | Year | Opened? | Used for |
|---|---|---|---|
| Marshall and Palmer, "The distribution of raindrops with size", J. Meteorology 5 | 1948 | Yes (retyped copy) | A1 |
| Wikipedia, "Raindrop size distribution" | n/a | Yes | A1 |
| P. Austin, UBC ATSC 301 Marshall-Palmer notebook | 2024 | Yes | A1, H |
| Lane, Kasparis, Michaelides, Metzger, arXiv:1707.05225 | 2017 | Yes (PDF text) | A2 velocity formulas |
| Bringi, Thurai, Baumgardner, AMT 11 | 2018 | Yes | A2 context |
| Wikipedia, "Rain" | n/a | Yes (first part) | A3, A4 |
| Wikipedia, "Beard and Chuang model" | n/a | Yes | A3 |
| Garg and Nayar, "Photometric Model of a Rain Drop", Columbia tech report | 2004 (from file name) | Yes (PDF text) | A1, A3, B1, E4 |
| Garg and Nayar, "Photorealistic Rendering of Rain Streaks", SIGGRAPH | 2006 | Yes (PDF text) | B1 |
| Garg and Nayar, "Vision and Rain", IJCV 75 | 2007 | Yes (PDF text) | A2, B2 |
| Columbia CAVE rain streak database page and pipeline page | n/a | Yes | B1 |
| Rousseau, Jolivet, Ghazanfarpour, "Realistic real-time rain rendering" | 2006 (not printed in text) | Yes (PDF text) | A2, B2, B3 |
| Tatarchuk, "Artist-Directable Real-Time Rain Rendering in City Environments", SIGGRAPH course ch. 3 | 2006 | Yes (PDF text) | B4, D, E2, G2 |
| Tariq, "Rain", NVIDIA whitepaper | 2007 | Yes (PDF text) | B5 |
| Lagarde, "Water drop 1: Observe rainy world" | 2012 | Yes | D, G3 |
| Lagarde, "Water drop 2a" | 2012 | Yes | B6, E2, E4 |
| Lagarde, "Water drop 2b" | 2013 | Yes | B6, C4, C5, D |
| Lagarde, "Water drop 3a" | 2013 | Yes | C3 |
| Lagarde, "Water drop 3b" | 2013 | Yes | C1, C4 |
| Lagarde, "Water drop 4a: Reflecting wet world" | 2013 | Yes | G3 |
| Seymour, fxguide, "Game environments Part C" | 2013 | Yes | C5 |
| Lekner and Dorf, "Why some things are darker when wet", Applied Optics 27(7) | 1988 | Yes (Fermat's Library copy, via summary) | C1 |
| Jensen, Legakis, Dorsey, "Rendering of Wet Materials" | 1999 | Paper page only | C2 |
| Wikipedia, "Capillary wave" | n/a | Yes | D |
| Kaneda, Kagawa, Yamashita, "Animation of Water Droplets on a Glass Plate" | 1993 | Abstract page only | E2 |
| par-term rain.glsl (derived from Heartfelt) | n/a | Yes | E1 |
| greentec, "Shadertoy - Rain drops" | 2019 | Yes | E1 |
| Shadertoy "Heartfelt", BigWings | 2017 | No (403) | E1 |
| Stern, Tadmor, Miron, Vinod, "Furmidge Equation Revisited", Langmuir | 2025 | Yes | E3 |
| Conover, Science News, on Hooshanginejad and Lee, Phys. Rev. Fluids 7 | 2022 | News article only | E3 |
| Weir, Strange, Heffley, FHWA-RD-79-84 | 1978 | Catalogue record only | F1 |
| Flintsch et al., "Splash and Spray Assessment Tool Development Program", FHWA | 2014 | Catalogue record only | F1 |
| Hargreaves, "MotoGP: spray and wakes" | 2009 | Yes | F3 |
| Narasimhan and Nayar, "Shedding Light on the Weather", CVPR | 2003 | Yes (PDF text) | G1, G2 |
| Montero-Martínez and García-García, Atmósfera 39 | 2025 | Yes (PDF text) | G1 |
| GDC Vault, "Simulating Tropical Weather in 'Far Cry 6'" | 2022 | Session page only | B7 |
| PlayStation Blog, Driveclub weather | 2014 | Yes | B7 |
| Xbox Wire, Forza Motorsport 6 rain | 2015 | Yes | B7 |
| Hill and McAuley, SIGGRAPH 2013 PBS course page (Hoffman talk) | 2013 | Course page only | H |
| Stanford CS348B Lecture 14 page | 2022 | Page title only | H |
| Real-Time Rendering 4th ed. online bibliography | 2018 | Partly | H |

---

## Not verified / gaps

- **Gunn and Kinzer 1949** and **Atlas et al. 1973** and **Atlas and Ulbrich 1977** primary papers were not opened. The two Atlas formulas are confirmed through one secondary source (arXiv:1707.05225). The 10.3 coefficient lost its decimal point in that PDF's text.
- **Beard and Chuang 1987** primary paper not opened. Coefficients come from Wikipedia and from the table in Rousseau et al. No closed-form axis ratio was found.
- **AMS Glossary** rain and drizzle definitions: site returned 403. Rain classes are from Wikipedia.
- **Atlas 1953, "Optical extinction by rainfall"**: not opened. The $V = 11.6 R^{-0.63}$ and $V = 9.3 R^{-0.67}$ laws come from a search snippet of a 1983 DTIC review that returned 403. The "$\sigma \approx 0.2 R^{0.67}$" in the brief is not confirmed. My derived values are $0.25 R^{0.63}$ to $0.31 R^{0.67}$ $\mathrm{km^{-1}}$ (empirical) and $0.365 R^{0.63}$ (Marshall-Palmer).
- **Garg and Nayar 2004 report, velocity equation (3)**: text garbled. Use $v = 200\sqrt{a}$ from the 2007 paper or the Atlas 1973 form.
- **Streak database**: paper says about 6300 images and 400 MB. The download page says 3150 images and 50 MB. Licence not stated.
- **Rousseau et al.**: venue and year not printed in the PDF text I read.
- **Lekner and Dorf**: read through a page summary of the Fermat's Library copy. The corrected $p \approx 0.475$ and the wet-absorption interpolation need a check against the PDF.
- **Jensen et al. 1999** and **Weidlich and Wilkie 2007**: PDFs not opened. Details are from the paper page and from Lagarde 3a.
- **Lagarde "Water drop 4b"**: does not exist. The author said in 2016 he does not plan to write it.
- **"Physically based wet surfaces" SIGGRAPH 2012 talk**: no evidence it exists. Lagarde's SIGGRAPH 2012 talk (with Zanuttini) is on parallax-corrected cubemaps. "Moving Frostbite to PBR" (Lagarde and de Rousiers) is SIGGRAPH 2014 and is not about rain. Do not cite a wet-surfaces SIGGRAPH talk.
- **Heartfelt**: original page not opened. Licence text is from third-party quotes only.
- **Kaneda et al. 1993** and **Hooshanginejad and Lee 2022**: only abstract or news coverage read. No numbers for critical drop size or wind speed were found. The 5 mm critical width in E3 is my own estimate.
- **Chen et al.** (real-time drops on surfaces): not searched to a confirmed paper. Related titles seen in search only: Wang, Mucha, Turk, "Water drops on surfaces" (SIGGRAPH 2005), and Zhang et al., "A Deformable Surface Model for Real-Time Water Drop Animation" (2012).
- **Tire spray**: no equation, threshold speed or film depth was read from any report. The four mechanisms are from search snippets. Everything quantitative in F is reasoning.
- **Game talks**: nothing found for Driveclub (talk), Gran Turismo, Forza Horizon, Project CARS, Microsoft Flight Simulator, or stock Unreal or Unity rain. The Far Cry 6 GDC slides were not read.
- **Real-Time Rendering 4th ed.**: bibliography only partly read. Chapter numbers not checked against the book.
- **Ripple speed in thin films** and **shallow-water numbers** in D are my reasoning, not sourced.
- All "Reasoning" tables were computed from the formulas shown. They were not compared with measured data.
