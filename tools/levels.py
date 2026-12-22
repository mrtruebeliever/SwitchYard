"""Every track plan of the game. gen_levels.py turns this into src/c/levels.h, which both the drawing
and the movement use.

Nodes are (x, y, heading) on a 200 x 228 screen; heading in degrees: 0 right, 90 down, 180 left, -90 up.
On the round watch the plan is bent into the circle. The first letter tells what a node is:
  T tunnel   J junction (the first edge that leaves it is how it starts)   G signal   M merge   P just a point
  c chick  f frog  p pig  e elephant  b bunny  x fox: the station of that animal
Junctions and signals belong to the buttons from top to bottom: one = SELECT, two = UP and DOWN, three = all.

Trains: animal, then L long  X express  G ghost, @2 = second tunnel, :3 = seconds after the train before it
(otherwise 'gap'); 'pace' stretches all of them, in percent (chosen with tune.py). warn = how many tenths of a second before the switch the arrow starts to blink.
"""

LEVELS = [
    # ---- 1 meadow ------------------------------------------------------------------------------------
    dict(world=0, speed=30, gap=8, pace=100, warn=30, new='SWITCH',
         nodes=dict(T=(12, 132, 0), J=(84, 132, 0), c=(172, 78, 0), f=(172, 190, 0)),
         edges='T>J J>c J>f', trains='c f f c'),
    dict(world=0, speed=33, gap=6.5, pace=90, warn=28, cows=['T>J'],
         nodes=dict(T=(100, 208, -90), J=(100, 142, -90), p=(34, 82, 180), e=(166, 82, 0)),
         edges='T>J J>e J>p', trains='p e p p e e'),
    dict(world=0, speed=34, gap=6.5, pace=80, warn=26, cows=['J1>J2'],
         nodes=dict(T=(12, 84, 0), J1=(76, 84, 0), J2=(112, 146, 70), c=(174, 80, 0), f=(174, 190, 0), p=(36, 190, 180)),
         edges='T>J1 J1>c J1>J2 J2>f J2>p', trains='c f p f c p c'),
    dict(world=0, speed=36, gap=5.6, pace=90, warn=25, evening=1, flip=1, cows=['T>J2'],
         nodes=dict(T=(12, 196, 0), J2=(78, 196, 0), J1=(108, 124, -90), b=(172, 196, 0), e=(38, 76, 180), x=(172, 82, 0)),
         edges='T>J2 J2>b J2>J1 J1>x J1>e', trains='b x e x b e e b'),
    dict(world=0, speed=36, gap=5.4, pace=80, warn=24, new='THREE', cows=['T>J2'],
         nodes=dict(T=(10, 134, 0), J2=(58, 134, 0), J1=(108, 88, 0), J3=(108, 180, 0),
                    c=(174, 62, 0), p=(174, 112, 0), f=(174, 161, 0), e=(174, 210, 0)),
         R=dict(J3=(106, 174, 0), f=(178, 156, 0), e=(160, 214, 40)),
         edges='T>J2 J2>J1 J2>J3 J1>c J1>p J3>f J3>e', trains='c p e f p c f e'),
    dict(world=0, speed=40, gap=4.8, pace=78, warn=22, evening=1, cows=['T>J1'],
         nodes=dict(T=(190, 70, 180), J1=(128, 70, 180), J2=(88, 128, 120), J3=(92, 176, 90),
                    c=(32, 70, 180), x=(32, 140, 180), b=(32, 210, 180), f=(172, 206, 0)),
         edges='T>J1 J1>c J1>J2 J2>x J2>J3 J3>f J3>b', trains='x c f b f x c b f x'),

    # ---- 2 seaside -----------------------------------------------------------------------------------
    dict(world=1, speed=36, gap=7, pace=80, warn=22, new='LONG',
         nodes=dict(T=(12, 76, 0), J=(86, 92, 40), e=(174, 104, 0), c=(150, 206, 0)),
         edges='T>J J>e J>c', trains='e cL eL c:5 eL c'),
    dict(world=1, speed=38, gap=5.6, pace=90, warn=21, flip=1,
         nodes=dict(T=(12, 200, 0), J2=(70, 186, -40), J1=(104, 122, -60), p=(174, 190, 0), b=(174, 98, 0), e=(38, 76, 180)),
         edges='T>J2 J2>J1 J2>p J1>b J1>e', trains='pL b eL p bL e b:4.2 pL e'),
    dict(world=1, speed=40, gap=4.6, pace=60, warn=20, new='LOOP',
         nodes=dict(T=(12, 196, 0), M=(74, 198, 0), J2=(130, 176, -60), J1=(108, 92, -160),
                    f=(174, 92, 0), x=(36, 72, 180), P=(44, 138, 90)), R=dict(P=(54, 138, 90), M=(80, 198, 0)),
         edges='T>M P>M M>J2 J2>f J2>J1 J1>x J1>P', trains='f x f x x f x f'),
    dict(world=1, speed=40, gap=4.4, pace=60, warn=20, new='TWO', evening=1,
         nodes=dict(T1=(12, 66, 0), T2=(12, 194, 0), J1=(84, 74, 15), J2=(84, 186, -15),
                    c=(174, 62, 0), e=(174, 112, 0), p=(174, 161, 0), b=(174, 210, 0)),
         edges='T1>J1 J1>c J1>e T2>J2 J2>p J2>b', trains='c p@2:3 e b@2:2.6 c p@2:2.4 e:4 b@2:2 e p@2:2'),
    dict(world=1, speed=42, gap=4.4, pace=90, warn=19, flip=1,
         nodes=dict(T1=(12, 100, 0), T2=(50, 212, -90), M=(76, 112, 20), J0=(96, 124, 20), J1=(126, 92, -60), J2=(124, 162, 80),
                    f=(174, 84, 0), x=(118, 58, -100), c=(174, 200, 30), p=(108, 214, 140)), R=dict(x=(116, 68, -90), J1=(126, 100, -60), J0=(96, 130, 20), J2=(124, 166, 80)),
         edges='T1>M T2>M M>J0 J0>J1 J0>J2 J1>f J1>x J2>c J2>p',
         trains='f c@2 xL p@2 c f@2 pL x@2 cL f@2'),
    dict(world=1, speed=45, gap=3.6, pace=110, warn=18, evening=1,
         nodes=dict(T=(188, 206, 180), J3=(122, 206, 180), J2=(78, 156, -80), J1=(92, 96, -40),
                    b=(34, 206, 180), e=(32, 100, 180), c=(100, 62, -90), x=(174, 96, 0)), R=dict(c=(100, 68, -90), J1=(92, 102, -40)),
         edges='T>J3 J3>b J3>J2 J2>J1 J2>e J1>x J1>c', trains='xL b e c:3 eL x:3.2 b cL b:3 x e c'),

    # ---- 3 mountains ---------------------------------------------------------------------------------
    dict(world=2, speed=38, gap=4.4, pace=55, warn=18, new='SIGNAL',
         nodes=dict(T1=(12, 84, 0), G=(76, 98, 35), c=(174, 186, 0), T2=(12, 190, 0), P=(66, 182, -25), e=(174, 86, 0)),
         edges='T1>G G>c T2>P P>e', trains='c e@2:5 c:1.2 e@2:4 e@2:4 c:1.2 c:4 e@2:1'),
    dict(world=2, speed=40, gap=4, pace=70, warn=18, flip=1,
         nodes=dict(T1=(12, 90, 0), J=(78, 92, 10), G=(74, 194, -10), T2=(12, 196, 0), p=(174, 80, 0), f=(174, 192, 0), b=(122, 58, -90)), R=dict(b=(122, 67, -90), p=(174, 86, 0), J=(78, 96, 10)),
         edges='T1>J J>p J>f T2>G G>b', trains='p b@2:2 f b@2:2.6 f p b@2:2.2 f b@2:2 p'),
    dict(world=2, speed=40, gap=4.6, pace=120, warn=17, new='EXPRESS',
         nodes=dict(T=(188, 88, 180), J1=(130, 88, 180), J2=(84, 152, 100), x=(32, 82, 180), e=(172, 198, 0), c=(34, 200, 180)),
         edges='T>J1 J1>x J1>J2 J2>e J2>c', trains='x eX c xX:3.6 e cX x eX:3 c xX'),
    dict(world=2, speed=42, gap=3.8, pace=88, warn=17, evening=1,
         nodes=dict(T1=(12, 72, 0), J1=(66, 72, 15), G=(70, 182, -20), T2=(12, 190, 0), J3=(130, 150, 0),
                    f=(172, 62, 0), b=(102, 212, 95), p=(174, 110, -45), x=(174, 200, 60)),
         edges='T1>J1 J1>f J1>b T2>G G>J3 J3>p J3>x',
         trains='b p@2:2 f x@2:2 b p@2:1.6 b x@2:2 f p@2 b x@2:1.4'),
    dict(world=2, speed=44, gap=3.8, pace=105, warn=16, flip=1,
         nodes=dict(T=(12, 76, 0), M=(86, 88, 25), J1=(116, 104, 40), J2=(142, 154, 90), J3=(108, 196, 180),
                    c=(174, 84, 0), e=(174, 206, 60), P=(62, 140, -90), b=(32, 208, 180)), R=dict(b=(22, 206, 180), e=(178, 210, 60), P=(66, 140, -90)),
         edges='T>M P>M M>J1 J1>c J1>J2 J2>e J2>J3 J3>b J3>P',
         trains='c e b cX eL b c eX:2.8 b e cL b'),
    dict(world=2, speed=46, gap=3.3, pace=95, warn=15, evening=1,
         nodes=dict(T1=(12, 80, 0), J1=(62, 84, 15), T2=(12, 200, 0), G=(74, 190, -30), J2=(132, 148, 0),
                    x=(174, 64, 0), f=(174, 202, 60), p=(174, 112, -45), c=(107, 212, 95)),
         edges='T1>J1 J1>x J1>c T2>G G>J2 J2>p J2>f',
         trains='c p@2:1.6 xX f@2 c:2.4 p@2:1.2 x fL@2:2 c p@2 xX:2 cL f@2:1.4 p@2:2.4 c'),

    # ---- 4 night city --------------------------------------------------------------------------------
    dict(world=3, speed=42, gap=4.4, pace=90, warn=14, new='GHOST',
         nodes=dict(T=(12, 90, 0), J1=(72, 98, 25), J2=(112, 158, 60), c=(174, 84, 0), p=(174, 188, 0), b=(40, 196, 180)),
         edges='T>J1 J1>c J1>J2 J2>p J2>b', trains='cG p bG c pG:3.6 bG c pG b cG'),
    dict(world=3, speed=44, gap=3.7, pace=130, warn=13, flip=1,
         nodes=dict(T=(100, 214, -90), J3=(100, 160, -90), J1=(58, 104, -90), J2=(136, 132, -90),
                    e=(30, 64, -110), f=(82, 64, -70), x=(174, 112, 0), c=(134, 64, -90)),
         edges='T>J3 J3>J1 J3>J2 J1>e J1>f J2>x J2>c', trains='e xG f cL x:3 eG c fX x eL cG f:3 x'),
    dict(world=3, speed=46, gap=3.1, pace=150, warn=12,
         nodes=dict(T1=(12, 72, 0), G1=(74, 84, 30), J2=(128, 132, 40), T2=(12, 160, 0), J3=(72, 162, -10),
                    f=(174, 138, 0), b=(140, 208, 90), e=(174, 66, 0), p=(84, 212, 90)),
         edges='T1>G1 G1>J2 J2>f J2>b T2>J3 J3>e J3>p',
         trains='f e@2:1 b eG@2:1.4 p@2 fX b:2 e@2:1 fG e@2:1.2 p@2 bL e@2:1.4 f'),
    dict(world=3, speed=48, gap=3, pace=115, warn=11, flip=1,
         nodes=dict(T1=(12, 70, 0), T2=(12, 196, 0), J1=(66, 74, 25), J3=(66, 192, -25), J2=(128, 134, 0), M=(114, 134, 0),
                    c=(174, 62, 0), x=(174, 112, 0), e=(174, 161, 0), b=(174, 210, 0)),
         edges='T1>J1 J1>c J1>M T2>J3 J3>b J3>M M>J2 J2>x J2>e',
         trains='c b@2:1.5 x e@2:2.6 cG b@2:1.5 e:2.4 x@2:2.6 cX bG@2:1.4 xL e@2 c b@2:1.2'),
    dict(world=3, speed=50, gap=2.9, pace=85, warn=10,
         nodes=dict(T=(188, 72, 180), M=(118, 74, 180), J1=(94, 82, 155), J2=(62, 134, 90), J3=(92, 200, 0),
                    c=(32, 68, 180), f=(32, 196, 150), x=(174, 204, 0), P=(140, 138, -90)),
         edges='T>M P>M M>J1 J1>c J1>J2 J2>J3 J2>f J3>x J3>P',
         trains='c x f cX xG f:2.4 c xL cG:2.6 f x cX fG x:2.4 f c'),
    dict(world=3, speed=52, gap=2.6, pace=110, warn=9, flip=1,
         nodes=dict(T1=(12, 76, 0), J1=(68, 82, 15), T2=(12, 206, 0), G=(74, 196, -30), J2=(132, 146, -5),
                    x=(174, 62, 0), f=(174, 202, 60), p=(174, 110, -45), c=(107, 212, 95)),
         edges='T1>J1 J1>x J1>c T2>G G>J2 J2>p J2>f',
         trains='c p@2:1.2 xX f@2 cG:2 p@2:1 x fL@2:1.8 cX p@2 xG:1.6 cL f@2:1.2 pG@2:2 c x fX@2:1.4 p@2'),

    # ---- the endless line ----------------------------------------------------------------------------
    dict(world=0, speed=36, gap=5, warn=18, endless=1,
         nodes=dict(T=(10, 134, 0), J2=(58, 134, 0), J1=(108, 88, 0), J3=(108, 180, 0),
                    c=(174, 62, 0), p=(174, 112, 0), f=(174, 161, 0), e=(174, 210, 0)),
         R=dict(J3=(106, 174, 0), f=(178, 156, 0), e=(160, 214, 40)),
         edges='T>J2 J2>J1 J2>J3 J1>c J1>p J3>f J3>e', trains='c'),
]

LEVELS += [dict(LEVELS[-1], world=w) for w in (1, 2, 3)]   # the same line in every world

# The road on the world map: six stops, and where the road comes in and goes out.
MAPS = [
    [(-10, 176, 0), (54, 178, 0), (100, 196, 0), (148, 172, -60), (112, 128, 180), (62, 104, -45), (124, 82, 0), (212, 82, 0)],
    [(-10, 76, 0), (56, 76, 0), (104, 100, 60), (58, 142, 180), (56, 194, 0), (116, 180, -30), (162, 128, -45), (212, 100, 0)],
    [(-10, 92, 0), (56, 96, 45), (62, 162, 90), (116, 196, 0), (156, 150, -90), (104, 124, 180), (124, 82, 0), (212, 82, 0)],
    [(-10, 72, 0), (58, 72, 0), (106, 96, 90), (58, 140, 180), (58, 194, 0), (124, 182, -35), (156, 124, -90), (212, 78, 0)],
]
