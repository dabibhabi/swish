![[Screenshot 2026-11-26 at 2.23.22 PM.png]]
## Triage (2026-11-26)

| Bug | Finding | Cause (one line) |
|---|---|---|
| B1 tunnel grass | [`QN-04`](queens-network/README.md) | `CorridorGround.cpp:74` skips tube stations, so the grass height over the tube is borrowed from nearby streets and lands between road and ceiling |
| B2 lamps detached | [`VP-07`](vehicle-physics-and-assets/README.md) (existing, now owner-confirmed) + [`VP-25`](vehicle-physics-and-assets/README.md) | lens glass skips `m_body_attitude`; lenses write no velocity, so TAA / motion blur smear them |
| B2 choppy turning | [`CL-04`](core-loop-input-and-timing/README.md) | 60 Hz sleep cap on top of FIFO vsync gives uneven frame pacing; rigid chase cam shows it most in turns |
| B3 LIE profile | [`QN-05`](queens-network/README.md) | LIE height is DEM ground only; nothing lifts it onto the LIC viaduct, so the real Greenpoint Ave cut reads as a dip |

## Visual bugs
### B1
When heading to bodren avenue to exit 13, the road has a grass lane above it, it looks like it was rendered into the tunnel which should not be there.
![[Pasted image 20261126140853.png|574]]
**Logs Below**
```
corridor] Queens, next exit 13 in 0.66 mi: Borden Avenue [corridor] s= 0.270/29.994 mi lat= +6179 EB main y=164 lanes=2.00 shift= +0 renderZ= -344916 segs=40 [corridor] Queens, next exit 13 in 0.66 mi: Borden Avenue [corridor] s= 0.270/29.994 mi lat= +6179 EB main y=164 lanes=2.00 shift= +0 renderZ= -344916 segs=40 [corridor] Queens, next exit 13 in 0.66 mi: Borden Avenue [corridor] s= 0.270/29.994 mi lat= +6179 EB main y=164 lanes=2.00 shift= +0 renderZ= -344916 segs=40 [corridor] Queens, next exit 13 in 0.66 mi: Borden Avenue
```



### B2 
- rear lights and headlights are not connected to the car, it looks like it doesnt move with the car
- When driving and turning, the move looks choppy when driving
![[Screenshot 2026-11-26 at 2.17.50 PM.png]]



### B3
Long island Expressway when entering is wrong , it enters to a bridge and then goes under when its on greenpoint ave and then goes back up as a bridge, and the bqe entrance to the long island expressway from brooklyn is an underpass ,
![[Screenshot 2026-11-26 at 2.20.03 PM.png]]

 i provided example pictures below
#### E1
![[Screenshot 2026-11-26 at 2.21.08 PM.png]]

#### E2


![[Screenshot 2026-11-26 at 2.21.39 PM.png]]

#### E3
![[Screenshot 2026-11-26 at 2.22.02 PM.png]]

#### E4![[Screenshot 2026-11-26 at 2.22.33 PM.png]]

#### E5
![[Screenshot 2026-11-26 at 2.23.22 PM 1.png]]