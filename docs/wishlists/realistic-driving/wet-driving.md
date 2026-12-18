# Wet braking, cornering and recoverable hydroplaning

A driver who approaches the same puddle slowly, quickly, or while turning should experience three distinguishable outcomes. Build the experiment around one visible patch and repeatable input. Inspect the road sample first, then the tire force, then the car trajectory. [Road-water experiment](rain-and-materials.md) · [Implementation sequence](implementation-plan.md)

## Reproduce the existing response

Swish already combines integrated wetness, body speed and a procedural film proxy. The default film scale is 1.4 times the local pool mask times wetness. At full wetness and a mask of 0.7 the film proxy is 0.98. Raising the mask to 0.72 makes it 1.008. These dimensionless values straddle the current hydroplaning gate. The main bicycle-model path filters film over time. The rigid chassis path computes the center film directly and passes a single friction coefficient to the chassis. Keep traces from each path and from any transition between them. [Grip functions](../../../src/scene/Entity/WetGrip.h) · [Vehicle integration](../../../src/scene/Entity/CarEntity.cpp)

With the default speed parameters, the fraction of grip loss attributed to planing is modeled by

$$
t=\operatorname{clamp}\!\left(\frac{|v|-28}{4},0,1\right),\qquad
q=\begin{cases}0 & f<1,\\3t^2-2t^3 & f\ge 1.\end{cases}
$$

Here $v$ is in meters per second and $f$ is the film proxy the function receives, after any filtering by its caller. At $30$ m/s, $t=0.5$. Evaluate the two example film values in steady state. The older model returns $q=0$ for the first and $q=0.5$ for the second. This discontinuity in the depth axis is a candidate explanation for an abrupt transition. Log it during the actual maneuver before retuning. Real onset depends on road surface, tread, inflation, water depth and speed. Treat the existing thresholds as gameplay calibration. [TxDOT hydraulic design manual](https://www.txdot.gov/content/txdotoms/us/en/manuals/des/hyd/chapter-10--storm-drains/section-4--pavement-drainage/hydroplaning.html)

## Spend the available grip once

Use a flat-road stopping calculation as an independent test oracle for a deliberately simplified case. With constant normal load $mg$ and constant friction coefficient $\mu$, the maximum friction force is $\mu mg$. Integrating $v\,dv/dx=-\mu g$ from initial speed $v_0$ to rest gives the braking distance

$$
d=\int_0^{v_0}\frac{v}{\mu g}\,dv=\frac{v_0^2}{2\mu g}.
$$

At $20$ m/s, $g=9.81$ m/s² and example coefficients of $0.9$ and $0.6$, the ideal braking distances are $22.7$ m and $34.0$ m. Those are classroom numbers. Swish has changing friction, drive and brake distribution, tire slip and aerodynamic forces. Test the isolated constant-friction case against the calculation. For the actual vehicle measure distance from brake input to rest, entry speed, minimum speed and yaw.

Braking and cornering use the same tire contact. A first approximation for tire $i$ uses the friction circle with normal load $F_{z,i}$,

$$
F_{x,i}^2+F_{y,i}^2\le (\mu_i F_{z,i})^2 .
$$

If $F_z=4{,}000$ N and $\mu=0.60$, the combined capacity is $2{,}400$ N. With $1{,}800$ N already spent braking, the remaining lateral capacity is about $1{,}587$ N. Apply a force limit once at the point where both demands are known. Inspect the existing axle saturation before adding a second cap. This exercise omits load sensitivity and transient tire slip. [Vehicle code](../../../src/scene/Entity/CarEntity.cpp)

```tikz
\begin{document}
\begin{tikzpicture}[scale=0.85]
\draw[->] (-2.8,0) -- (3,0) node[right] {$F_x$};
\draw[->] (0,-2.8) -- (0,2.9) node[above] {$F_y$};
\draw[thick] (0,0) circle (2.4);
\draw[thick,->] (0,0) -- (1.8,1.587);
\draw[dashed] (1.8,0) -- (1.8,1.587) -- (0,1.587);
\node[below] at (1.75,0) {$1.8$};
\node[left] at (0,1.587) {$1.59$};
\node at (0,-3.1) {force components in kN};
\end{tikzpicture}
\end{document}
```

The figure uses force magnitudes. Forward acceleration and braking carry opposite signs in the vehicle integrator. A circle suffices for the controlled case while measured combined-slip data would justify a richer envelope.

## Why left and right matter

A wet left wheel on a braking car can produce less braking force than the dry right wheel. Define forward as positive $x$, left as positive $y$, and yaw positive counterclockwise when viewed from above. For equal track $w$ the longitudinal-force contribution is

$$
M_z = -\sum_i y_i F_{x,i} = \frac{w}{2}(F_{x,R}-F_{x,L}),
$$

where the forces on each side are summed and braking forces are negative. For $w=1.6$ m, left-side braking of $-1{,}000$ N and right-side braking of $-2{,}000$ N produce $-800$ N·m, a rightward moment. Flipping the wet patch should flip this contribution. Water drag is a separate force opposing travel through water and can change the net moment. Reduced friction by itself on a coasting, unsteered car need not produce any yaw.

```mermaid
graph LR
    A[Stable road contact locations] --> B[Four local film samples]
    B --> C[Contact wetness history]
    C --> D[Local friction and force capacity]
    E[Brake and steering request] --> D
    D --> F[Sum forces and moments]
    F --> G[Speed and yaw trace]
```

## Implementation experiments

1. **Observe four wheels.** At a fixed physics timestamp obtain the contact positions from vehicle pose and wheel geometry. Use the same road coordinates as the visual patch. Log four raw samples plus the current center sample while driving forward, turning and crossing a rebase. The debug spray path provides a starting point for world positions, but its render timing must be reconciled with the physics clock. [App update](../../../src/core/App/App.cpp)
2. **Measure time response.** For a constant input $u$ and time constant $\tau$, solving $\dot f=(u-f)/\tau$ gives $f_{n+1}=u+(f_n-u)e^{-\Delta t/\tau}$. A step from zero reaches about 63.2% of $u$ at one time constant. The existing film filter uses $\tau=0.12$ s by default. Torture-test a sharp pool edge at two physics steps, with the same distance traveled, before choosing per-tire filtering or changing the gate. Store any history with the contact that owns it and define initialization on vehicle reset and mode handoff.
3. **Drive the simplest model that answers the question.** An axle-averaged wheel sample can test front-to-rear grip timing on the bicycle model. To reproduce a left/right braking moment, preserve side-specific forces through the chassis force sum. Inspect all consumers of the single coefficient, including steering assist and rigid chassis inputs. Applying the same mean coefficient to four wheels would erase the signal in the worked example. Compare a continuous, bounded film transition with the existing gate in isolated sweeps, then choose based on the traces and recovery feel.
4. **Calibrate with paired runs.** Start with constant entry speed and input, dry versus uniformly wet. Next mirror a split-water patch, then release brakes and steering to test recovery on dry pavement. Keep a separate zero-input coasting run to test a future water-drag term. Check both tire model paths, finite forces, dry trajectories and sensitivity to timestep. Build on current physics tests and compare any intentional golden trajectory change before accepting it. [Car physics tests](../../../tests/test_car_physics.cpp) · [Golden car runs](../../../tests/test_golden_car.cpp)

## Workbook proof

Predict the direction of yaw in the split-water braking example before opening the force logs. If both tires give different samples and the moments still agree, inspect the first place the values are averaged. If equal samples yield asymmetric yaw, check contact coordinates, force directions and steering offsets. Accept the experiment when mirrored wet patches produce mirrored *increments relative to the dry control*, continuous recovery is visible in the force traces, and the player can see the responsible puddle from the cockpit. Record Mac CPU frame cost with the four contact queries active. [Workbook tasks 31–34](../../../workbook/README.md)
