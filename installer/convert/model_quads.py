"""Triangles joined two by two into quads: about 18 % fewer polygons to place and to draw on each fighter.

Two triangles of a part with a common edge, the same texture and the same colours along that edge make one quad. The GPU
cuts a quad into (0, 1, 2) and (1, 3, 2): the picture is the same, dot for dot, as long as the game takes both halves for
seen, or both for hidden. A quad that folds when the fighter moves is marked: the game then judges its two halves.

Which triangles to join is in installer/data/joined_triangles.txt, chosen once by trying each quad at thousands of angles
with the joints of the body turned at random. A line: number of the model in ttt-models.bin, number of the part, then the
pairs, as numbers of polygons in the part; "f" after a pair that folds."""
import collections
import re

from .paths import DATA


def read_pairs(path=DATA / "joined_triangles.txt"):
    """{model: {part: [(triangle, triangle, folds)]}}."""
    out = collections.defaultdict(dict)
    for line in path.read_text(encoding="utf-8").splitlines():
        if line and not line.startswith("#"):
            model, part, *pairs = line.split()
            pairs = [re.fullmatch(r"(\d+)\+(\d+)(f?)", pair).groups() for pair in pairs]
            out[int(model)][int(part)] = [(int(a), int(b), int(fold == "f")) for a, b, fold in pairs]
    return dict(out)


def _join(first, second, folds):
    """The quad of two triangles: the corner that only the first one has, the common edge, the corner of the second."""
    for a in range(3):
        for b in range(3):
            alone, start, end = (a + 2) % 3, a, (a + 1) % 3             # the edge runs the other way in the second one
            if all(_corner(first, x) == _corner(second, y) for x, y in ((start, (b + 1) % 3), (end, b))):
                corners = [(first, alone), (first, start), (first, end), (second, (b + 2) % 3)]
                colours = first.colours if len(first.colours) == 1 else [f.colours[k] for f, k in corners]
                return first._replace(kind=first.kind[:2] + "4", corners=[f.corners[k] for f, k in corners],
                                      colours=colours, uv=[f.uv[k] for f, k in corners], folds=folds)
    raise AssertionError("two triangles without a common edge")


def _corner(face, k):
    return face.corners[k], face.uv[k], face.colours[k % len(face.colours)]


def triangles(faces):
    """The triangles that the GPU draws, each one with all that shows on the screen: joining must not change them."""
    count = collections.Counter()
    for f in faces:
        for half in ((0, 1, 2),) if len(f.corners) == 3 else ((0, 1, 2), (1, 3, 2)):
            count[(f.kind[:2], tuple(sorted(_corner(f, k) for k in half)), f.texture, f.two_sided, f.bias)] += 1
    return count


def join(parts, pairs):
    """parts: as models.read_model gives them; pairs: {part: [(triangle, triangle, folds)]} of this model."""
    for p in parts:
        if p["index"] in pairs:
            faces, taken = p["faces"], set()
            quads = [_join(faces[a], faces[b], folds) for a, b, folds in pairs[p["index"]]]
            for a, b, _ in pairs[p["index"]]:
                taken |= {a, b}
            assert len(taken) == 2 * len(quads), "a triangle is joined twice"
            p["faces"] = [f for k, f in enumerate(faces) if k not in taken] + quads
            assert triangles(faces) == triangles(p["faces"]), "joining changed the picture"
