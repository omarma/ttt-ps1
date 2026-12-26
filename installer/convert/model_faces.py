"""Simpler faces for the models: about 27 % fewer shaded polygons on the head.

No vertex is created. Inner vertices of the face go away in symmetrical pairs (y, -y) and their polygons are sewn to a
neighbour, where the shape changes least. Hair (flat polygons), edges and joints are kept; no polygon turns over and no
quad folds.

The game decides whether a quad is seen from its corners 0, 1 and 3, rounded to the pixel: a quad where this triangle is
thin disappears whole at some angles and leaves a hole in the cheek. Each new quad is tried at VIEWS angles, at the size
of a match, in its four possible orders of corners, which look the same; a quad that jumps too often is refused.

The head is made of two or three parts (21, 22, 23) that hand over vertices and colours through the scratchpad. Each
value gets a name (sort, part, rank in the arcade model); the work is done on these names, then each read is written
again with the slot where its name really is, also when an optional part (24 to 29) is not drawn.

The choices use whole numbers, so that they do not depend on the processor or on the version of Python; only the
directions of the VIEWS and the cost of a change are decimal numbers.
"""
import collections
import functools
import math
import random
import struct

import numpy as np

from .model_hands import as_triangle, dot, normal, outline, sub

HEAD = (21, 22, 23)
SHARE = 0.27                    # share of the shaded polygons to remove
SYMMETRY = 2                    # a vertex and the mirror of its opposite one are closer than this
VIEWS = 1200                    # angles tried: all around, head bent by 27 degrees at most
SCALE = 22 / 285                # pixels a unit: head of 22 pixels, as in a match
HOLE = 3                        # pixels lost from which a hole is seen
MAX_JUMPS = VIEWS * 2 // 100    # tries, out of both sides of the views, where a sewn quad may leave a hole
FAR_UV = 32                     # texels: farther, a sewn corner keeps its coordinate
MAX_SLOTS = 110
OPTIONAL = frozenset(range(24, 30))
# Parts not drawn: none, only one, or all but one
CASES = [frozenset(), *(frozenset([i]) for i in range(24, 30)), *(OPTIONAL - {i} for i in range(24, 30))]
ZERO = ("zero",)                # name of colour 0, always there


class NotApplicable(ValueError):
    """The head keeps its polygons."""


def same_side(q):
    """Quad that folds little: cosine of at least 1/5 between its two triangles."""
    a, b = normal([q[0], q[1], q[2]]), normal([q[1], q[3], q[2]])
    return any(a) and any(b) and dot(a, b) >= 0 and 25 * dot(a, b) ** 2 >= dot(a, a) * dot(b, b)


# --- Quads that jump ----------------------------------------------------------------------------------------------

def _views():
    """Directions of the screen (right, down) in the space of the head, and fractions of a pixel."""
    rand, right, down = random.Random(1), [], []
    for _ in range(VIEWS):
        z, t = rand.uniform(-.45, .45), rand.uniform(0, 2 * math.pi)        # z: vertical axis of the head
        right.append((-math.sin(t), math.cos(t), 0.0))
        down.append((-z * math.cos(t), -z * math.sin(t), math.sqrt(1 - z * z)))
    return np.array(right).T, np.array(down).T, np.array([[rand.random(), rand.random()] for _ in range(VIEWS)]).T


RIGHT, DOWN, SHIFT = _views()
ORDERS = ((0, 1, 2, 3), (3, 2, 1, 0), (1, 3, 0, 2), (2, 0, 3, 1))       # same outline, same direction


@functools.lru_cache(maxsize=None)
def best_order(points):
    """(number of tries where the quad is rejected although it would cover HOLE pixels or more, order of the corners);
    the first order wins a tie."""
    p = np.array(points, float)

    def pixels(axis, shift):
        # written out: a matrix product may round differently from one processor to the next
        return np.floor((p[:, :1] * axis[0] + p[:, 1:2] * axis[1] + p[:, 2:] * axis[2]) * SCALE + shift)

    x, y = pixels(RIGHT, SHIFT[0]), pixels(DOWN, SHIFT[1])

    def area(a, b, c):
        return (x[b] - x[a]) * (y[c] - y[a]) - (x[c] - x[a]) * (y[b] - y[a])

    # the two ways to cut the quad in triangles; each order tests one triangle and draws the cut without it
    cuts = [(area(0, 1, 2), area(1, 3, 2)), (area(0, 1, 3), area(3, 2, 0))]
    covers = [(np.maximum(a, 0) + np.maximum(b, 0) >= 2 * HOLE, np.minimum(a, 0) + np.minimum(b, 0) <= -2 * HOLE)
              for a, b in cuts]
    jumps = []
    for tested, (front, back) in ((cuts[1][0], covers[0]), (cuts[1][1], covers[0]), (cuts[0][1], covers[1]),
                                  (cuts[0][0], covers[1])):
        jumps.append(np.count_nonzero((tested <= 0) & front) + np.count_nonzero((tested >= 0) & back))
    best = min(range(4), key=jumps.__getitem__)
    return jumps[best], ORDERS[best]


def reorder(face, points):
    """The quad in its best order."""
    order = best_order(tuple(points))[1]
    return face._replace(corners=[face.corners[k] for k in order], uv=[face.uv[k] for k in order],
                         colours=[face.colours[k] for k in order] if len(face.colours) > 1 else face.colours)


# --- Names of the values in the scratchpad and in the shared tables -----------------------------------------------
# A list (vertices or normals) of a part: copies from the scratchpad, copies from the shared table, own values, and the
# joints of the first own values, in the order of the game:
#   A        joined with the shared table, stored in both places
#   B0, B1   joined with a value of the shared table, of the scratchpad
#   C0, C1   left in the shared table, in the scratchpad
#   D        weighted in place
# With no weight, C only leaves a copy and D does nothing: the value is still that of the model (name "v" for a vertex,
# "n" for a normal); otherwise the value is only known by its place (name "s").
JOINTS = ("A", "B0", "B1", "C0", "C1", "D")
Joint = collections.namedtuple("Joint", "kind weight raw place")         # raw: byte of the file with the weight


def padded(raw):
    return bytes(raw) + bytes(-len(raw) % 4)


def read_joints(raw):
    joints, p = [], 0
    for kind in JOINTS:
        n = struct.unpack_from("<I", raw, p)[0]
        p += 4
        for k in range(n):
            if kind == "D":
                joints.append(Joint(kind, raw[p + k] & 0xF, raw[p + k], 0))
            else:
                place, weight = raw[p + 2 * k:p + 2 * k + 2]
                joints.append(Joint(kind, weight & (0x1F if kind == "A" else 0xF), weight,
                                    (place - 2) // 2 if kind[1:] == "1" else place))
        p += (n + 3) // 4 * 4 if kind == "D" else (n + 1) // 2 * 4
    return joints


def write_joints(joints):
    out = b""
    for kind in JOINTS:
        chosen = [j for j in joints if j.kind == kind]
        if kind == "D":
            raw = bytes(j.raw for j in chosen)
        else:
            raw = b"".join(bytes((2 * j.place + 2 if kind[1:] == "1" else j.place, j.raw)) for j in chosen)
        out += struct.pack("<I", len(chosen)) + padded(raw)
    return out


def read_deposits(raw):
    """The joints of the normals: C0 and C1 only, without weights."""
    joints, p = [], 0
    for kind in ("C0", "C1"):
        n = struct.unpack_from("<I", raw, p)[0]
        joints += [Joint(kind, 0, 0, b // 2) for b in raw[p + 4:p + 4 + n]]
        p += 4 + (n + 3) // 4 * 4
    return joints


def write_deposits(joints):
    chosen = [[j for j in joints if j.kind == kind] for kind in ("C0", "C1")]
    return b"".join(struct.pack("<I", len(c)) + padded([2 * j.place for j in c]) for c in chosen)


def describe(parts):
    """{part: {stream: lists with names instead of values}}; `first`: slot of the first copy."""
    out = {}
    for p in parts:
        if p["empty"]:
            continue
        v, n, i = p["vertices"], p["normals"], p["index"]
        joints = read_joints(v["joints"])
        known = [j.kind[0] in "CD" and j.weight == 0 for j in joints] + [True] * len(v["own"])
        out[i] = {"vertices": dict(first=0, scratch=[(b - 2) // 2 for b in v["scratch"][:v["n_scratch"]]],
                                   shared=list(v["shared"][:v["n_shared"]]), joints=joints,
                                   own=[("v" if known[k] else "s", i, k) for k in range(len(v["own"]))])}
        if n is not None:
            out[i]["normals"] = dict(first=1, scratch=[b // 2 for b in n["scratch"][:n["n_scratch"]]],
                                     shared=[b // 2 for b in n["shared"][:n["n_shared"]]],
                                     joints=read_deposits(n["joints"]), own=[("n", i, k) for k in range(len(n["own"]))])
    return out


def first_own(d):
    """Slot of the first own value of a list."""
    return d["first"] + len(d["scratch"]) + len(d["shared"])


def play(model, stream):
    """Content of the scratchpad and of the shared table while the model is drawn, in each of the CASES. For each part:
    `scratch` and `shared` before it, `after` = scratchpad after its own values, `joined` = values its joints read."""
    scratch, shared, out = [{} for _ in CASES], [{} for _ in CASES], {}
    for i in sorted(model):
        d = model[i].get(stream)
        if d is None:
            continue
        r = out[i] = dict(scratch=[dict(s) for s in scratch], shared=[dict(t) for t in shared], after=[])
        base = first_own(d)
        joined = [[None] * len(CASES) for _ in d["joints"]]
        for case, (s, t) in enumerate(zip(scratch, shared)):
            if i in CASES[case]:
                r["after"].append({})
                continue
            for k, place in enumerate(d["scratch"]):    # in order: a copy may read a copy already made
                s[d["first"] + k] = s.get(place)
            for k, place in enumerate(d["shared"]):
                s[d["first"] + len(d["scratch"]) + k] = t.get(place)
            for k, name in enumerate(d["own"]):
                s[base + k] = name
            r["after"].append(dict(s))
            for k, j in enumerate(d["joints"]):
                table = s if j.kind[1:] == "1" else t
                if j.kind[0] in "AB":
                    joined[k][case] = table.get(j.place)
                if j.kind[0] in "AC":
                    table[j.place] = d["own"][k]
        r["joined"] = [tuple(x) for x in joined]
    return out


def content(tables, i, place):
    """Names found at a place in each case where part i is drawn."""
    return tuple(None if i in case else table.get(place) for case, table in zip(CASES, tables))


def reads(model, stream):
    """What each part reads, case by case: {part: (scratchpad copies, shared table copies, joints)}."""
    out = {}
    for i, played in play(model, stream).items():
        d = model[i][stream]
        n = len(d["scratch"])
        copies = [content(played["after"], i, d["first"] + k) for k in range(n + len(d["shared"]))]
        out[i] = copies[:n], copies[n:], played["joined"]
    return out


# --- Reduction ----------------------------------------------------------------------------------------------------

def _uv_distance(a, b):
    """Square of the distance in texels."""
    return ((a & 255) - (b & 255)) ** 2 + ((a >> 8) - (b >> 8)) ** 2


def sew(faces, pairs, points):
    """The faces once each vertex a is glued to b; None if a polygon turns over or folds."""
    target, nearby = dict(pairs), collections.defaultdict(list)
    ends = set(target.values())
    for i, f in faces:
        for k, v in enumerate(f.corners):
            if v in ends:
                nearby[v, f.texture].append((i, f.colours[k] if len(f.colours) > 1 else None, f.uv[k]))
    out = []
    for i, f in faces:
        if not any(v in target for v in f.corners):
            out.append((i, f))
            continue
        corners, colours, uv = [target.get(v, v) for v in f.corners], list(f.colours), list(f.uv)
        for k, v in enumerate(f.corners):
            known = nearby.get((corners[k], f.texture)) if v in target else None
            if not known:
                continue

            def distance(x):
                return _uv_distance(x[2], uv[k])

            here = [x for x in known if x[0] == i and x[1] is not None]
            if len(colours) > 1 and here:               # a colour is only seen in its part
                colours[k] = min(here, key=distance)[1]
            closest = min(known, key=distance)
            if distance(closest) <= FAR_UV ** 2:
                uv[k] = closest[2]
        before = normal([points[v] for v in f.corners])
        f = f._replace(corners=corners, colours=colours, uv=uv)
        distinct = len(set(corners))
        if distinct < len(corners):
            if distinct < 3:
                continue                                # flat now
            f = as_triangle(f)
            if f is None:
                return None
        moved = [points[v] for v in f.corners]
        after = normal(moved)
        if not any(before) or not any(after) or dot(before, after) < 0:
            return None
        if len(moved) == 4:
            halves = [normal([moved[k] for k in half]) for half in ((0, 1, 2), (1, 3, 2))]
            if (any(dot(n, before) < 0 for n in halves) or not same_side(moved)
                    or best_order(tuple(moved))[0] > MAX_JUMPS):
                return None
        out.append((i, f))
    return out


def shaded(faces):
    return sum(f.kind[0] == "G" for _, f in faces)


def _candidates(around, points, free):
    """(cost, vertex a, neighbour b) of the possible changes, cheapest first. The cost is the sum of the squared
    distances from b to the planes of the polygons around a."""
    out = []
    for a, faces in around.items():
        if a not in free or any(f.kind[0] != "G" or any(v not in points for v in f.corners) for _, f in faces):
            continue
        edges, planes = collections.Counter(), []
        for _, f in faces:
            c = outline(f.corners)
            j = c.index(a)
            edges[c[j - 1]] += 1
            edges[c[(j + 1) % len(c)]] += 1
            n = normal([points[v] for v in f.corners])
            if any(n):
                planes.append((n, dot(n, n)))
        if any(n != 2 for n in edges.values()):
            continue                                    # on an edge: kept
        first = min(i for i, _ in faces)
        for b in edges:
            if b[1] <= first:                           # a part cannot read a vertex drawn after it
                move, cost = sub(points[b], points[a]), 0
                for n, square in planes:
                    cost += dot(n, move) ** 2 / square
                out.append((cost, a, b))
    return sorted(out)


def reduce_faces(faces, points, free):
    """faces: [(part, face with names for corners and colours)]. Removes pairs of vertices until the wanted share is
    reached."""
    goal = round(shaded(faces) * (1 - SHARE))

    def opposite(a, around):
        """The vertex on the other side of the face (a itself in the middle)."""
        x, y, z = points[a]
        if y == 0:
            return a
        gaps = ((v, sub(points[v], (x, -y, z))) for v in around if v in points)
        return min((v for v, gap in gaps if dot(gap, gap) < SYMMETRY ** 2), default=None)

    changed = False
    while shaded(faces) > goal:
        around = collections.defaultdict(list)
        for i, f in faces:
            for v in f.corners:
                around[v].append((i, f))
        candidates = _candidates(around, points, free)
        possible = {(a, b) for _, a, b in candidates}
        for _, a, b in candidates:
            a2, b2 = opposite(a, around), opposite(b, around)
            if a2 is None or b2 is None:
                continue
            if a2 == a and b2 != b:
                continue                                # a vertex of the middle does not go to one side
            if a2 != a and (a2 == b or b2 == a or (a2, b2) not in possible):
                continue
            sewn = sew(faces, [(a, b), (a2, b2)], points)
            if sewn is not None and shaded(sewn) < shaded(faces):
                faces, changed = sewn, True
                break
        else:
            break
    if not changed:
        raise NotApplicable("no vertex to remove")
    return faces


# --- Slots ---------------------------------------------------------------------------------------------------------

def fits(wanted, found):
    """The content found is what the arcade model reads. A case where it already read something else does not count."""
    return all(x == y or x != wanted[0] for x, y in zip(wanted, found))


def _find(tables, i, wanted):
    """First place that always holds the wanted value when part i is drawn."""
    for place in sorted(set().union(*tables)):
        # the first case, where every part is drawn, settles most places
        if tables[0].get(place) == wanted[0] and fits(wanted, content(tables, i, place)):
            return place
    return None


def _is_deposit(joint):
    return joint is not None and joint.kind[0] == "C" and joint.weight == 0


class _Missing(Exception):
    """A value (name, None if never written) that part `part` does not find. where: "copy", "joint" (scratchpad) or
    "table" (joint with the shared table)."""

    def __init__(self, name, part, where):
        super().__init__(name, part, where)
        self.name, self.part, self.where = name, part, where


class Recoder:
    """Builds the lists of the head again: only the values that someone reads stay, taken in the scratchpad when they
    are still there (by increasing slot, none is covered before it is read), otherwise in the shared table. The
    accessories keep all their values. needs: {part: names its faces read}. prefer_deposit: a covered value rather goes
    through its deposit of the arcade model than through one more copy."""

    def __init__(self, model, stream, needs, prefer_deposit):
        self.model, self.stream, self.prefer_deposit = model, stream, prefer_deposit
        self.wanted = reads(model, stream)
        self.head = [i for i in HEAD if i in model and stream in model[i]]
        self.pairs = {}                                 # {part: [(own value, its joint or None)]}
        for i in self.head:
            d = model[i][stream]
            self.pairs[i] = list(zip(d["own"], d["joints"] + [None] * len(d["own"])))
        self.kept = {i: needs[i] | {a for a, j in self.pairs[i] if j is not None and not _is_deposit(j)}
                     for i in self.head}
        self.deposits = set()                           # (name, kind) of the deposits that a later part needs
        self.for_accessories = {t[0] for i, lists in self.wanted.items() if i in OPTIONAL for x in lists for t in x}
        self.moved = {}                                 # {accessory: {old slot: new slot}}

    def _kept_joint(self, name, joint):
        return joint if not _is_deposit(joint) or (name, joint.kind) in self.deposits else None

    def _own_values(self, i, d):
        """Own values and joints of a part of the head; returns the (key, value) it must copy from other parts."""
        values = [(a, self._kept_joint(a, j)) for a, j in self.pairs[i] if a in self.kept[i]]
        later = [self.kept[j] for j in self.head if j > i]

        def read_late(a):
            return 2 * (a in self.for_accessories) + (len(later) > 1 and a not in later[0] and a in later[1])

        # The joints first, in their order; at the end, what a distant part reads again: the parts drawn in between may
        # not cover it
        values.sort(key=lambda x: (x[1] is None, x[1] is None and read_late(x[0])))
        d["own"], d["joints"] = [a for a, _ in values], [j for _, j in values if j]
        return [(a, (a,) * len(CASES)) for a in sorted(self.kept[i] - {a for a, _ in self.pairs[i]}, key=str)]

    def _attempt(self):
        """The new lists of all the parts; raises _Missing."""
        stream = self.stream
        new = {i: {stream: dict(d[stream], joints=list(d[stream]["joints"]))}
               for i, d in self.model.items() if stream in d}
        for i in sorted(new):
            if i < HEAD[0]:
                continue
            d, old = new[i][stream], self.model[i][stream]
            so_far = {k: new[k] for k in new if k <= i}
            played = play(so_far, stream)[i]
            if i in self.head:
                copies = self._own_values(i, d)
            else:
                copies = list(enumerate(self.wanted[i][0] + self.wanted[i][1], d["first"]))
            scratch, shared = [], []
            for key, value in copies:
                place = _find(played["scratch"], i, value)
                if place is not None and place >= d["first"]:
                    scratch.append((place, key))
                    continue
                place = _find(played["shared"], i, value)
                if place is None:
                    raise _Missing(value[0], i, "copy")
                shared.append((place, key))
            scratch.sort(key=lambda x: x[0])
            # two copies of the same value: the second one would read a slot already covered
            if any(place < d["first"] + k for k, (place, _) in enumerate(scratch)):
                raise NotApplicable("same value copied twice")
            d["scratch"], d["shared"] = [place for place, _ in scratch], [place for place, _ in shared]
            if i not in self.head:
                self.moved[i] = {key: d["first"] + k for k, (_, key) in enumerate(scratch + shared)}
                old_base, base = first_own(old), first_own(d)
                self.moved[i].update({old_base + k: base + k for k in range(len(d["own"]))})
            self._check_joints(i, d, play(so_far, stream)[i])
        return new

    def _check_joints(self, i, d, played):
        """Gives the joints the slots of their values."""
        wanted = self.wanted[i][2]
        if i in self.head:
            wanted = [t for (a, j), t in zip(self.pairs[i], wanted) if a in self.kept[i] and self._kept_joint(a, j)]
        for k, value in enumerate(wanted):
            joint = d["joints"][k]
            if joint.kind == "B1":
                place = _find(played["after"], i, value)
                if place is None:
                    raise _Missing(value[0], i, "joint")
                d["joints"][k] = joint._replace(place=place)
            elif joint.kind[0] in "AB" and not fits(value, played["joined"][k]):
                raise _Missing(value[0], i, "table")

    def _provide(self, missing):
        """Keeps the missing value in one more part, or its deposit."""
        a, i = missing.name, missing.part
        if a is None:
            raise NotApplicable(f"part {i} reads a value never written")
        if missing.where == "joint" and i in self.head and a not in self.kept[i]:
            self.kept[i].add(a)
            return
        deposit = next(((a, j.kind) for part in self.head if part < i for name, j in self.pairs[part]
                        if name == a and _is_deposit(j) and (a, j.kind) not in self.deposits), None)
        before = [j for j in self.head if a[1] <= j < i and a not in self.kept[j]]
        if missing.where != "table" and before and not (self.prefer_deposit and deposit):
            self.kept[before[-1]].add(a)
        elif deposit:
            self.deposits.add(deposit)
            self.kept[a[1]].add(a)
        else:
            raise NotApplicable(f"value {a} not found for part {i}")

    def run(self):
        """(lists, {part of the head: {name: slot}}, {accessory: {old slot: new slot}})."""
        for _ in range(300):
            try:
                new = self._attempt()
                break
            except _Missing as missing:
                self._provide(missing)
        else:
            raise NotApplicable("no end to the missing values")
        played, slots = play(new, self.stream), {}
        for i in self.head:
            d, after = new[i][self.stream], played[i]["after"][0]
            end = first_own(d) + len(d["own"])
            if end > MAX_SLOTS:
                raise NotApplicable("too many values for the scratchpad")
            slots[i] = {after[slot]: slot for slot in reversed(range(d["first"], end))}
        return new, slots, self.moved


def recode(model, stream, needs):
    try:
        return Recoder(model, stream, needs, False).run()
    except NotApplicable:
        return Recoder(model, stream, needs, True).run()


# --- Whole head ---------------------------------------------------------------------------------------------------

def _head_faces(parts, vertices, normals):
    """The faces of the head [(part, face)] with names for corners and colours."""
    out = []
    for i in HEAD:
        if i in parts and parts[i]["faces"]:
            v, n = vertices[i]["after"][0], normals[i]["after"][0]
            for f in parts[i]["faces"]:
                f = f._replace(corners=[v.get(slot) for slot in f.corners],
                               colours=[n.get(c // 4) if c // 4 else ZERO for c in f.colours])
                if None in f.corners or None in f.colours:
                    raise NotApplicable("value never written")
                out.append((i, f))
    return out


def simplify(parts):
    """Simplifies the head of the parts (as models.read_model gives them) in place; returns the picture it must give."""
    present = {p["index"]: p for p in parts if not p["empty"]}
    head = [i for i in HEAD if i in present and present[i]["faces"]]
    last_parts = [present[i] for i in sorted(present) if i >= HEAD[0]]
    if not head:
        raise NotApplicable("no head")
    if any(present[i]["pose_table"] or present[i]["normals"] is None for i in head):
        raise NotApplicable("head with several poses")
    if any(p["vertices"]["first"] != 2 * p["vertices"]["base"] + 2 or
           p["normals"] is not None and p["normals"]["first"] // 4 != p["normals"]["base"] for p in last_parts):
        raise NotApplicable("joints elsewhere than on the first values")

    model = describe(parts)
    faces = _head_faces(present, play(model, "vertices"), play(model, "normals"))
    points = {name: present[i]["vertices"]["own"][name[2]][:3] for i in head for name in model[i]["vertices"]["own"]
              if name[0] == "v"}
    # vertices that another part or a joint reads
    outside = {name for i, (scratch, shared, joined) in reads(model, "vertices").items()
               for value in (joined if i in HEAD else scratch + shared + joined) for name in value}
    faces = [(i, reorder(f, [points[v] for v in f.corners])
              if len(f.corners) == 4 and all(v in points for v in f.corners) else f)
             for i, f in reduce_faces(faces, points, set(points) - outside)]
    expected = _picture(present, model, faces)

    corners = {i: {v for j, f in faces if j == i for v in f.corners} for i in head}
    colours = {i: {c for j, f in faces if j == i for c in f.colours} - {ZERO} for i in head}
    new_vertices, vertex_slots, moved_vertices = recode(model, "vertices", corners)
    new_normals, normal_slots, moved_normals = recode(model, "normals", colours)
    changes = []
    for p in last_parts:
        i, v, n = p["index"], p["vertices"], p["normals"]
        change = {}
        d = new_vertices[i]["vertices"]
        lists = dict(scratch=padded([2 * slot + 2 for slot in d["scratch"]]), shared=padded(d["shared"]),
                     joints=write_joints(d["joints"]))
        header = dict(lists, n_scratch=len(d["scratch"]), n_shared=len(d["shared"]),
                      first=2 * (len(d["scratch"]) + len(d["shared"])) + 2)
        if any(v[k] != lists[k] for k in lists):
            if any(v[k] != pose[k] for pose in p["poses"] for k in lists):
                raise NotApplicable("poses with different copies")
            change["poses"] = [{**pose, **header} for pose in p["poses"]]
        change["vertices"] = {**v, **header, "own": [v["own"][name[2]] for name in d["own"]]}
        if n is not None:
            d = new_normals[i]["normals"]
            change["normals"] = dict(
                first=4 * (1 + len(d["scratch"]) + len(d["shared"])), n_scratch=len(d["scratch"]),
                scratch=padded([2 * slot for slot in d["scratch"]]), n_shared=len(d["shared"]),
                shared=padded([2 * slot for slot in d["shared"]]), own=[n["own"][name[2]] for name in d["own"]],
                joints=write_deposits(d["joints"]))
        if i in head:
            slots = {**{name: 4 * slot for name, slot in normal_slots[i].items()}, ZERO: 0}
            change["faces"] = [f._replace(corners=[vertex_slots[i][v] for v in f.corners],
                                          colours=[slots[c] for c in f.colours]) for j, f in faces if j == i]
        elif p["faces"]:
            slots = {4 * old: 4 * new for old, new in moved_normals.get(i, {}).items()}
            change["faces"] = [f._replace(corners=[moved_vertices[i][v] for v in f.corners],
                                          colours=[slots.get(c, c) for c in f.colours]) for f in p["faces"]]
        changes.append((p, change))
    for p, change in changes:
        p.update(change)
    return expected


def _picture(present, model, faces):
    """What the model draws, without any slot number: faces of the head, joints, faces of the accessories."""
    def value(name):
        if name is None or name == ZERO:
            return name
        kind, i, k = name
        if kind == "n":
            return i, tuple(present[i]["normals"]["own"][k])
        return i, tuple(present[i]["vertices"]["own"][k]), kind == "s"

    def values(names):
        return tuple(map(value, names))

    vertices, normals = play(model, "vertices"), play(model, "normals")
    head = sorted(repr((i, f.kind, values(f.corners), values(f.colours), f[3:])) for i, f in faces)
    joined = [[values(names) for names in played["joined"] if any(names)]
              for stream in (vertices, normals) for _, played in sorted(stream.items())]
    accessories = []
    for i in sorted(OPTIONAL & set(present)):
        for f in present[i]["faces"] or ():
            corners = [values(content(vertices[i]["after"], i, slot)) for slot in f.corners]
            colours = [values(content(normals[i]["after"], i, c // 4)) if c // 4 and i in normals else c
                       for c in f.colours]
            accessories.append(((i, f.kind, f[3:]), corners + colours))
    return head, joined, accessories


def picture(parts):
    """The picture of a model read from its file."""
    present, model = {p["index"]: p for p in parts if not p["empty"]}, describe(parts)
    return _picture(present, model, _head_faces(present, play(model, "vertices"), play(model, "normals")))


def same_picture(wanted, found):
    """Compares two pictures, apart from the cases where the arcade model already read something else."""
    def same(a, b):
        return a == b or (isinstance(a, tuple) and isinstance(b, tuple) and len(a) == len(b) and fits(a, b))

    def all_same(a, b):
        return len(a) == len(b) and all(map(same, a, b))

    return (wanted[0] == found[0] and len(wanted[1]) == len(found[1]) and all(map(all_same, wanted[1], found[1]))
            and len(wanted[2]) == len(found[2])
            and all(a[0] == b[0] and all_same(a[1], b[1]) for a, b in zip(wanted[2], found[2])))
