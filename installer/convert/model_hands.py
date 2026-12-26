"""Mittens for the hands of the models: the four fingers become one block, the thumb stays apart.

Palm, back, wrist and thumb are kept. A finger is a chain of four rings of three vertices (a triangular prism); the four
fingers become a box of rectangular section along the four stations of the rings: 16 vertices and 13 quads instead of
about 44 polygons. The vertices at the base of the fingers are glued to the four corners of the first station.

The corners come from the fingers of the character, pose by pose (envelope of the rings). The box shows the texture of
the fingers from the edge of the index to the edge of the little finger: when they are drawn side by side, they stay so.

Sums of decimal numbers are written out: sum() rounds them differently from one version of Python to the next.
"""
import itertools
import math

HANDS = (16, 20)                # parts of a model
SAME_DRAWING = 48               # texels: farther apart, two coordinates belong to different drawings
OUTLINE = (0, 1, 3, 2)          # a quad stores its corners in Z order


class NotApplicable(ValueError):
    """No four fingers of four rings, or fingers joined to the rest of the body: the hand keeps its polygons."""


# --- Geometry, also used by model_faces ---------------------------------------------------------------------------

def sub(a, b):
    return a[0] - b[0], a[1] - b[1], a[2] - b[2]


def add(a, b):
    return a[0] + b[0], a[1] + b[1], a[2] + b[2]


def scale(a, k):
    return a[0] * k, a[1] * k, a[2] * k


def dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def cross(a, b):
    return a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]


def outline(corners):
    """Corners of a polygon in the order of its outline."""
    return list(corners) if len(corners) == 3 else [corners[k] for k in OUTLINE]


def normal(points):
    """Normal of a polygon, not of unit length (exact for whole numbers)."""
    q, n = outline(points), (0, 0, 0)
    for a, b in zip(q, q[1:] + q[:1]):
        n = add(n, cross(a, b))
    return n


def as_triangle(face):
    """The triangle left of a quad with a doubled corner; None if the doubled corners do not follow each other."""
    v = face.corners
    j = next((j for j in range(4) if v[OUTLINE[j]] == v[OUTLINE[(j + 1) % 4]]), None)
    if j is None:
        return None
    kept = [OUTLINE[(j + 1 + k) % 4] for k in range(3)]
    return face._replace(kind=face.kind[:2] + "3", corners=[v[k] for k in kept], uv=[face.uv[k] for k in kept],
                         colours=[face.colours[k] for k in kept] if len(face.colours) > 1 else face.colours)


def _length(a):
    return math.sqrt(dot(a, a))


def _unit(a):
    return scale(a, 1 / (_length(a) or 1))


def _distance(a, b):
    return _length(sub(a, b))


def _total(numbers):
    total = 0
    for x in numbers:
        total += x
    return total


def _centre(points):
    return tuple(_total(p[k] for p in points) / len(points) for k in range(3))


# --- Fingers ------------------------------------------------------------------------------------------------------

def find_fingers(faces, points):
    """The four fingers, from the index to the little finger, as lists of rings from the base to the tip. They are found
    from the triangle at the tip: three vertices with three neighbours each. points: {slot: (x, y, z)}."""
    near = {}
    for f in faces:
        c = outline(f.corners)
        for a, b in zip(c, c[1:] + c[:1]):
            if a in points and b in points:
                near.setdefault(a, set()).add(b)
                near.setdefault(b, set()).add(a)

    def linked(ring, other):
        return sum(u in near[v] for v, u in zip(ring, other))

    found = []
    for f in faces:
        if len(f.corners) != 3 or not all(len(near.get(v, ())) == 3 for v in f.corners):
            continue
        rings, before = [list(f.corners)], set()
        while True:
            last = rings[-1]
            following = set().union(*(near[v] for v in last)) - set(last) - before
            if len(following) != 3:
                break
            best = max(itertools.permutations(sorted(following)), key=lambda ring: (
                linked(last, ring), -_total(_distance(points[v], points[u]) for v, u in zip(last, ring))))
            if linked(last, best) < 2:
                break
            rings.append(list(best))
            before = set(last)
        found.append(rings[::-1])
    thumbs, fingers = [f for f in found if len(f) == 3], [f for f in found if len(f) == 4]
    if len(thumbs) != 1 or len(fingers) != 4:
        raise NotApplicable(f"{len(fingers)} fingers of four rings, {len(thumbs)} thumbs")

    def base(finger):
        return _centre([points[v] for v in finger[0]])

    thumb = base(thumbs[0])
    index = base(min(fingers, key=lambda f: _distance(base(f), thumb)))
    return sorted(fingers, key=lambda f: _distance(base(f), index))


def stations(fingers, points):
    """For each of the four stations: origin, direction of the fingers, direction from the index to the little finger,
    thickness."""
    centres = [[_centre([points[v] for v in ring]) for ring in finger] for finger in fingers]
    origins = [_centre([finger[k] for finger in centres]) for k in range(4)]
    out = []
    for k in range(4):
        along = _unit(sub(origins[min(k + 1, 3)], origins[max(k - 1, 0)]))
        side = sub(centres[3][k], centres[0][k])
        across = _unit(sub(side, scale(along, dot(side, along))))
        out.append((origins[k], along, across, cross(along, across)))
    return out


def box_corners(fingers, points):
    """The 16 corners of the box; at each station (index, below), (little finger, below), (little finger, above),
    (index, above)."""
    out = []
    for k, (origin, along, across, up) in enumerate(stations(fingers, points)):
        edges = []
        for pair, outermost in ((fingers[:2], min), (fingers[2:], max)):
            ring = [sub(points[v], origin) for finger in pair for v in finger[k]]
            height = [dot(p, up) for p in ring]
            edges.append((outermost(dot(p, across) for p in ring), min(height), max(height),
                          _total(dot(p, along) for p in ring) / len(ring)))
        (x0, low0, high0, y0), (x1, low1, high1, y1) = edges
        for x, z, y in ((x0, low0, y0), (x1, low1, y1), (x1, high1, y1), (x0, high0, y0)):
            out.append(add(origin, add(add(scale(across, x), scale(up, z)), scale(along, y))))
    return out


# --- Mitten -------------------------------------------------------------------------------------------------------

def _texel_distance(a, b):
    return abs((a & 255) - (b & 255)) + abs((a >> 8) - (b >> 8))


def _glue_palm(faces, removed, glued, anchors, new):
    """The faces of the palm and of the back, moved from the base of the fingers to the four corners of the box."""
    anchor_uv = {}
    for f in faces:
        for v, uv in zip(f.corners, f.uv):
            if v in anchors:
                anchor_uv.setdefault((new + anchors.index(v), f.texture), set()).add(uv)

    def glued_uv(v, corner, uv, texture):
        """Coordinate the corner has in another face, if it is close enough in the texture."""
        if v == corner or anchors[corner - new] == v:
            return uv
        best = min(sorted(anchor_uv.get((corner, texture), ())), key=lambda x: _texel_distance(x, uv), default=uv)
        return best if _texel_distance(best, uv) <= SAME_DRAWING else uv

    kept = []
    for f in faces:
        if any(v in removed for v in f.corners):
            continue
        corners = [glued.get(v, v) for v in f.corners]
        if corners != f.corners:
            distinct = set(corners)
            if len(distinct) < 3 or all(v >= new for v in distinct):
                continue                                # flat, or wall between two fingers
            f = f._replace(corners=corners,
                           uv=[glued_uv(v, c, uv, f.texture) for v, c, uv in zip(f.corners, corners, f.uv)])
            if len(distinct) < len(corners):
                f = as_triangle(f)
                if f is None:
                    continue
        kept.append(f)
    return kept


def _finger_sides(faces, fingers, points, normals):
    """How the model orients its fingers: sign of the normals of the faces, then of the normals of the colours, seen
    from outside. Then the widest face of each finger and segment: (width, face, its coordinates at the start of the
    segment, those at the end), both from the index side to the other."""
    faces_out = normals_out = 0.0
    widest = {}
    frames = stations(fingers, points)
    for f in faces:
        if len(f.corners) != 4 or not all(v in points for v in f.corners):
            continue
        corners = [points[v] for v in f.corners]
        for i, rings in enumerate(fingers):
            for k in range(3):
                start, end = [v for v in f.corners if v in rings[k]], [v for v in f.corners if v in rings[k + 1]]
                if len(start) != 2 or len(end) != 2:
                    continue
                ends = [_centre([points[v] for v in ring]) for ring in rings[k:k + 2]]
                axis = scale(add(*ends), .5)
                outside = _unit(sub(_centre(corners), axis))
                faces_out += dot(_unit(normal(corners)), outside)
                if f.colours[0] in normals:
                    normals_out += dot(normals[f.colours[0]], outside)
                origin, _, across, _ = frames[k]
                width = _total(abs(dot(sub(points[a], points[b]), across)) for a, b in (start, end))
                if width > widest.get((i, k), (0,))[0]:
                    uv = dict(zip(f.corners, f.uv))
                    widest[i, k] = width, f, *(
                        [uv[v] for v in sorted(pair, key=lambda v: dot(sub(points[v], origin), across))]
                        for pair in (start, end))
    return faces_out, normals_out, widest


def _box_faces(box, new, widest, normals, faces_out, normals_out):
    """The 13 quads of the box: four a segment, and the tip."""
    out = []

    def add_face(corners, source, uv, middle):
        points = [box[j] for j in corners]
        outside = sub(_centre(points), middle)
        if dot(normal(points), outside) * faces_out < 0:
            corners, uv = [corners[k] for k in (1, 0, 3, 2)], [uv[k] for k in (1, 0, 3, 2)]
        colour = max(normals, key=lambda c: dot(normals[c], outside) * normals_out)
        out.append(source._replace(kind="FT4", corners=[new + j for j in corners], colours=[colour], uv=uv))

    for k in range(3):
        _, source, start, end = widest[0, k]
        _, other, other_start, other_end = widest[3, k]
        if source.texture != other.texture:             # index and little finger on two images: that of the index
            other_start, other_end = start, end
        # edge of the index, then edge of the little finger
        uv0 = start[0], other_start[1], other_start[1], start[0]
        uv1 = end[0], other_end[1], other_end[1], end[0]
        middle = _centre(box[4 * k:4 * k + 8])
        for i in range(4):
            j = (i + 1) % 4
            add_face([4 * k + i, 4 * k + j, 4 * k + 4 + i, 4 * k + 4 + j], source, [uv0[i], uv0[j], uv1[i], uv1[j]],
                     middle)
    add_face([12, 13, 15, 14], source, [uv1[0], uv1[1], uv1[3], uv1[2]], middle)
    return out


def _place_vertices(faces, base, count, new, gone, fixed):
    """{slot: vertex} after the change. The parts of the body share the slots, and the mitten never takes a new one (a
    part drawn before may have left a value after the vertices of the hand). It takes the place of the fingers, then the
    last vertices fill the holes, except the fixed ones."""
    used = {v for f in faces for v in f.corners}
    placed = {v: v for v in range(base, base + count) if v not in gone and (v in used or v in fixed)}
    free = [v for v in range(base, base + count) if v not in placed]
    if len(free) < 16:
        raise NotApplicable("not enough slots")
    placed.update({slot: new + j for j, slot in enumerate(free[:16])})
    while True:
        last = max(placed)
        hole = next((v for v in range(base, last) if v not in placed), None)
        if hole is None or last in fixed:
            return placed
        placed[hole] = placed.pop(last)


def mitten(poses, normals, faces, fixed):
    """(poses, faces) of the hand with a mitten. poses: vertex lists of the hand, the first one gives the shape;
    normals: normal list; fixed: slots that other parts read or write."""
    base, count = poses[0]["base"], len(poses[0]["own"])
    places = [{base + i: v[:3] for i, v in enumerate(pose["own"])} for pose in poses]
    points = places[0]
    fingers = find_fingers(faces, points)
    bases = {v for finger in fingers for v in finger[0]}
    removed = {v for finger in fingers for ring in finger[1:] for v in ring}
    if (removed | bases) & fixed:
        raise NotApplicable("a vertex of a finger is joined to another part")

    boxes = [box_corners(fingers, p) for p in places]
    new = base + count                                  # number of the first corner until the slots are chosen
    # The base is held by four real vertices of the hand, which follow each pose: no gap with the palm
    anchors = []
    for corner, finger in zip(boxes[0], (fingers[0], fingers[3], fingers[3], fingers[0])):
        anchors.append(min((v for v in finger[0] if v not in anchors), key=lambda v: _distance(points[v], corner)))
    for box, p in zip(boxes, places):
        box[:4] = [p[v] for v in anchors]
    glued = {v: new + min(range(4), key=lambda j: _distance(points[v], boxes[0][j])) for v in bases}

    out = _glue_palm(faces, removed, glued, anchors, new)
    directions = {(normals["base"] + i) * 4: _unit(n[:3]) for i, n in enumerate(normals["own"])}
    faces_out, normals_out, widest = _finger_sides([f for f in faces if any(v in removed for v in f.corners)], fingers,
                                                   points, directions)
    if any((i, k) not in widest for i in (0, 3) for k in range(3)):
        raise NotApplicable("part of a finger without a wide face")
    out += _box_faces(boxes[0], new, widest, directions, 1 if faces_out >= 0 else -1, 1 if normals_out >= 0 else -1)

    placed = _place_vertices(out, base, count, new, removed | bases, fixed)
    slot_of = {v: slot for slot, v in placed.items()}
    assert all(slot_of.get(v, v) == v for v in fixed if v < new)
    out = [f._replace(corners=[slot_of.get(v, v) for v in f.corners]) for f in out]
    changed = []
    for pose, box in zip(poses, boxes):
        own = pose["own"] + [(*map(round, corner), pose["own"][0][3]) for corner in box]
        changed.append(dict(pose, own=[own[placed.get(slot, base) - base] for slot in range(base, max(placed) + 1)]))
    return changed, out
