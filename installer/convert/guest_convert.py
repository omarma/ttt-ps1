"""Moves and voices of the guest fighters: from Tekken 3 PS1 to the tables of TTT.

A fighter of TTT is a row of 5,515 logical moves, the same meanings for everybody, each naming a physical move. The row
of a guest starts as that of an arcade fighter; the moves of the guest's own list, and the shared moves of Tekken 3 for
walking, jumping, crouching and lying, replace what they correspond to or take logical moves the base does not use. The
correspondence of the moves that every fighter suffers comes from the twelve fighters that both games have."""
import math
import struct
from collections import Counter, deque, namedtuple

from . import guest_anims
from .paths import work

# --- arcade program (game.bin, loaded at 0x80010000) and banked ROMs ---
BASE = 0x80010000
MOVES, MOVE_COUNT, MOVE_SIZE = 0x80036768, 7326, 52
FIGHTERS, FIGHTER_COUNT, FIGHTER_SIZE = 0x80093780, 33, 0x2B16      # u16 per logical move
LOGICAL = 5515
CANCELS, SHARED_CANCELS = 0x801B6204, 0x801B3740                    # 14 bytes per entry
HITS, HIT_COUNT = 0x800EC8BC, 4170                                  # 10 bytes
REACTIONS, REACTION_COUNT = 0x8019FF88, 1425                        # 56 bytes: 7 u32, 14 u16 logical moves
CURVES, CURVE_COUNT = 0x8002A9E0, 74                                # 10 s16: how a blow pushes back
COMMANDS, COMMAND_WORDS = 0x80010790, 322                           # u16 inputs, each command ended by 0
POSES, POSE_WORDS = 0x800EC558, 434                                 # s16 moves, each list ended by -1
GENERIC_THROWS, THROWS = 0x80016770, 0x800F6AC0                     # 28 bytes, the first u16 = move suffered
PROPERTIES, SOUND_LISTS = 0x8002AFA8, 0x80030D80
ANIMATION_TABLE = 0x3000000                                     # in the banked ROMs: scrambled address u32, size u32
ANIMATION_KEYS = {0x9: 0x2651 + 0x700E678B, 0xA: 0x63000000}

# --- formats ---
CANCEL = "<HBBHHHBBBB"      # command, key test, condition, value, logical move, kind, distance, first, last, start
CANCEL_T3 = "<HBBHHBBBB"    # the same without distance
Move = namedtuple("Move", "animation attributes identity cancels next turn hit push frames air_start air_end field_1b "
                          "sounds properties flags limb0 limb1 limb2 limb3 active_first active_last level zero "
                          "profile number")
MOVE = "<IIIIHHHhBBBBIIIBBBBBBBBHH"
MoveT3 = namedtuple("MoveT3", "animation attributes identity cancels next turn damage push frames air_start air_end "
                              "field_1b sounds properties flags limbs level active_first active_last field_33 "
                              "profile reaction counter_reaction")
MOVE_T3 = "<IIIIHHhhBBBBIIIIBBBBHHH"
SHARED, NO_MOVE, NONE = 0x40000000, 0x3FFFFFFF, 0xFFFFFFFF          # from SHARED up: in the list of all the fighters
SLOTS_T3 = 0xFB7            # logical moves of Tekken 3
IDLE = 56                   # logical move of TTT: standing
TAG_KEY = 0xED              # key test of a change of partner after a launching blow

# fighters of both games: (Tekken 3, TTT)
COMMON = [(0, 0), (1, 1), (2, 2), (4, 4), (5, 5), (6, 6), (7, 7), (8, 8), (9, 9), (10, 10), (12, 12), (13, 13)]

# Character number and number of the list of moves differ in Tekken 3 for these two.
GUESTS = [
    dict(name="DR.BOSCONOVITCH", character=19, moves=18, voice_t3=20, table=33, model=0x78, voice=40,
         base=4,                    # Yoshimitsu, for the moves the guest does not have
         first_sound=0x700, first_script=0x400,
         breath={25: 6},            # limb that breathes: frames added to its breaths of one frame
         provisional=0x4000,        # added to his logical moves in the lists of what an opponent suffers
         pose=0,                    # logical move of Tekken 3 played when he is chosen
         extra_rows={}, own_tags=False),
    dict(name="GON", character=17, moves=19, voice_t3=18, table=34, model=0x7A, voice=41,
         base=31,                   # Roger, as small as he is
         first_sound=0x720, first_script=0x500, breath={24: 8}, provisional=0x6000,
         pose=0xD67,
         extra_rows={21: 24, 22: 25},   # his tail: two parts with bones of their own
         own_tags=True),            # the partner changes of TTT do not suit a dinosaur
]

# Logical moves of the engine with the same meaning in both games: Tekken 3 -> TTT
FIXED = {
    0: 4, 1: 5, 2: 6,               # entrances
    3: IDLE, 0x28: 78,              # standing, crouching
    0x99: 207, 0x9D: 211, 0x9E: 212, 0x9F: 213,     # on the back: K.O., falls, lies, rises
    0xA6: 222, 0xA7: 223, 0xA8: 224,                # face down
    0xD65: 0x1290, 0xD66: 0x1291,   # loser on the ground, K.O.
    0xD67: 0x1292, 0xD68: 0x1293, 0xD69: 0x1294, 0xD6A: 0x1295, 0xD6C: 0x129C,      # wins, defeat
}
ENGINE = {*range(0x1290, 0x129D), 0x12C0}           # logical moves of TTT never given to anything else
# shared moves of Tekken 3 that a guest keeps: run, crouch, stand up, jumps, side steps, falls
SHARED_KEPT = {*range(0x25, 0x28), *range(0x2C, 0x34), *range(0x3C, 0x47), *range(0x84, 0x91),
               0x99, 0x9D, 0x9E, 0x9F, 0xA6}
LYING = {0x9D, 0x9E, 0x9F, 0xA7, 0xA8, 0xDF2, 0xEA1}
STANDING = {0x28, 0xDFF, 0xE5E, *range(0x15, 0x1B), *range(0x25, 0x28), *range(0x2C, 0x48), *range(0x89, 0x91)}
# moves where the series of moves suffered in a throw of the guest ends: the fighter is on his own again
FREE = {*FIXED, 6, 7, 8, 9, 0xA, 0xB, 0x15, 0x16, 0x18, 0x1A, 0x1B, 0x36, 0x38, 0x39, 0xAA, 0xDFF, 0xE5E}

# bones of a move: 24 is the breath of fire, 25 the other breaths and clouds
LIMBS = {**{i: i for i in range(24)}, 24: 24, 25: 25, 26: 24, 27: 25, 28: 25}


class Arcade:
    """Tables of the arcade game that the conversion reads."""

    def __init__(self):
        self.game, self.bank = work("game.bin").read_bytes(), work("bankedroms.bin").read_bytes()
        self.rows = [self.read(f"<{LOGICAL}H", FIGHTERS + FIGHTER_SIZE * t) for t in range(FIGHTER_COUNT)]
        self.moves = [Move(*self.read(MOVE, MOVES + MOVE_SIZE * g)) for g in range(MOVE_COUNT)]
        self.curves = [self.read("<10h", CURVES + 20 * k) for k in range(CURVE_COUNT)]
        # changes of partner: standing (shared by all the fighters), then on the back and face down (Yoshimitsu)
        self.standing_tags = [self.tag(self.read(CANCEL, SHARED_CANCELS + 14 * k)) for k in range(3, 18)]
        self.back_tags, self.front_tags = (
            [self.tag(c) for c in self.cancels(self.rows[4][slot]) if 0x4000 <= c[0] < 0x8000] for slot in (211, 223))
        poses = self.read(f"<{POSE_WORDS}h", POSES)
        self.pose_lists = [0] + [k + 1 for k, v in enumerate(poses[:-1]) if v == -1]
        words, self.commands, start = self.read(f"<{COMMAND_WORDS}H", COMMANDS), {}, 0
        for k, word in enumerate(words):
            if word == 0:
                self.commands.setdefault(words[start:k + 1], 0x800F + start)
                start = k + 1

    @staticmethod
    def tag(cancel):
        """The cancel, open to every fighter."""
        return cancel if cancel[1] == TAG_KEY else (cancel[0], 0, *cancel[2:])

    def read(self, layout, address):
        return struct.unpack_from(layout, self.game, address - BASE)

    def data(self, address, size):
        return self.game[address - BASE:address - BASE + size]

    def cancels(self, g):
        """Cancels of move g: they lie between those of its neighbours."""
        end = self.moves[g + 1].cancels if g + 1 < MOVE_COUNT else self.moves[g].cancels + 1
        return [self.read(CANCEL, CANCELS + 14 * k) for k in range(self.moves[g].cancels, end)]

    def list_bytes(self, table, index, entry, end):
        """A list of a table, up to the entry that starts with the u16 `end`."""
        if index == NONE:
            return b""
        start = address = table + entry * index
        while self.read("<H", address)[0] != end:
            address += entry
        return self.data(start, address + entry - start)

    def animation(self, g):
        """Address of the animation of move g in the banked ROMs."""
        address, = struct.unpack_from("<I", self.bank, ANIMATION_TABLE + 8 * self.moves[g].animation)
        return address + ANIMATION_KEYS[address >> 28] & 0xFFFFFFFF

    def frames(self, g):
        return self.bank[self.animation(g) & ~3]

    def reaction_moves(self, r):
        return self.read("<14H", REACTIONS + 56 * r + 0x1C)


class MoveList:
    """A file of moves of Tekken 3. An index from SHARED up is in `shared`, the list common to all the fighters."""

    def __init__(self, data, shared=None):
        self.data, self.shared = data, shared or self
        (self.count, self._cancels, self._moves, self._slots, self._sounds, self._properties, _, self._animations, _, _,
         self._limbs, _, _) = struct.unpack_from("<2xH12I", data)

    def slots(self):
        """Index of the move that this fighter plays for each logical move."""
        return struct.unpack_from(f"<{SLOTS_T3}I", self.data, self._slots)

    def move(self, index):
        owner, index = self.find(index)
        return MoveT3(*struct.unpack_from(MOVE_T3, owner.data, owner._moves + 56 * index))

    def find(self, index):
        return (self.shared, index - SHARED) if index >= SHARED else (self, index)

    def animation(self, place):
        """(file, start) of an animation."""
        owner, place = self.find(place)
        return owner.data, owner._animations + place

    def cancels(self, index):
        """Cancels up to the one that always happens, included."""
        owner, index = self.find(index)
        return read_cancels(owner.data, owner._cancels + 12 * index, {0xC000})

    def words(self, table, layout, index):
        """Endless entries of the lists of properties or sounds."""
        owner, index = self.find(index)
        size, place = struct.calcsize(layout), getattr(owner, table)
        while True:
            yield struct.unpack_from(layout, owner.data, place + size * index)
            index += 1

    def limbs(self, key, presets):
        """The 4 limbs that hit in a move."""
        if key == 0 or key >> 31:
            return 0, 0, 0, 0
        limbs = presets[key] if key in presets else self.data[self._limbs + key - 4:self._limbs + key]
        return tuple(LIMBS[limb] for limb in limbs)


def read_cancels(data, place, ends):
    out = []
    while not out or out[-1][0] not in ends:
        out.append(struct.unpack_from(CANCEL_T3, data, place))
        place += 12
    return out


def shared_moves(disc):
    return MoveList(disc.file(279))


# --- correspondences found from the common fighters ---

def match_curves(disc, arcade):
    """{place of a push curve of Tekken 3, in s16: number of the nearest curve of TTT, from 1}."""
    curves = {}
    for k in range(71):
        curve = disc.unpack("<10h", disc.at.push_curves + 20 * k)
        distance = [sum(abs(a - b) for a, b in zip(curve, other)) for other in arcade.curves]
        curves[10 * k] = distance.index(min(distance)) + 1
    return curves


def match_slots(disc, arcade):
    """{logical move of Tekken 3: that of TTT}, for the moves that any fighter can suffer or do."""
    shared, votes = shared_moves(disc), {}
    # Same blow, same fighter, both games: the moves it makes the opponent suffer correspond one by one.
    for fighter, table in COMMON:
        moves = MoveList(disc.moves_file(fighter), shared)
        alike = {}
        for g in arcade.rows[table]:
            m = arcade.moves[g]
            key = m.attributes, m.identity, arcade.frames(g), m.active_first, m.active_last, m.level
            alike.setdefault(key, []).append(m.hit)
        for index in moves.slots():
            if index >= NO_MOVE:
                continue
            m = moves.move(index)
            data, start = moves.animation(m.animation)
            hits = alike.get((m.attributes, m.identity, data[start], m.active_first, m.active_last, m.level), ())
            if len(hits) == 1 and hits[0] != 0xFFFF and m.active_first and not m.reaction >> 12:
                hit = HITS + 10 * hits[0]
                while arcade.read("<H", hit)[0] != 0xFFFF:
                    hit += 10
                ours = arcade.reaction_moves(arcade.read("<H", hit + 4)[0])
                for theirs, our in zip(disc.unpack("<14H", disc.at.reactions + 42 * m.reaction), ours):
                    votes.setdefault(theirs, Counter())[our] += 1
    slots = {theirs: count.most_common(1)[0][0] for theirs, count in votes.items()}

    # Then the shared moves of Tekken 3 that a move of TTT equals in every field.
    first_like = {}
    for slot, g in enumerate(arcade.rows[4]):
        m = arcade.moves[g]
        first_like.setdefault((arcade.frames(g), *_signature(m)), slot)
    for fighter in (4, 9):
        moves = MoveList(disc.moves_file(fighter), shared)
        for slot, index in enumerate(moves.slots()):
            if index >= SHARED and slot not in slots:
                m = shared.move(index)
                data, start = shared.animation(m.animation)
                like = first_like.get((data[start], *_signature(m)))
                if like is not None:
                    slots[slot] = like
    slots.update({theirs: ours for theirs, ours in FIXED.items() if theirs <= 3 or theirs >= 0xD65})
    return slots


def _signature(m):
    return (m.attributes, m.identity, m.air_start, m.air_end, m.push, m.field_1b, m.active_first, m.active_last,
            m.level)


# --- fields that only change numbers ---

def _condition(c):
    if c <= 36:
        return c
    if c <= 68:
        return c + 3
    return c + 0x1B if 0x45 <= c <= 0x4B else 0         # parries, reversals, conditions of a blow


def _kind(k):
    low = k & 0x3F
    low = {33: 32, 34: 36}.get(low, low + 2 if 35 <= low <= 44 else low)       # 33 and 34: throws, both sides
    return low | (k & 0x40) << 8 | (k & 0x80) << 8


def _flags(f):
    """Bits 0 to 7, the camera, are dropped; TTT has one more bit at 8, and the last four in another order."""
    return (f >> 8 & 0xFF | (f >> 16 & 0x3FF) << 9 | (f >> 28 & 1) << 19 | (f >> 29 & 1) << 20 | (f >> 31) << 21
            | (f >> 30 & 1) << 22)


def _properties(moves, index):
    """(events of a move for TTT: u16 frame, u8 value, u8 kind; damage of a throw, given by these events)."""
    out, damage = b"", 0
    if index != NONE:
        for frame, value, kind in moves.words("_properties", "<HBB", index):
            if not frame:
                break
            if 1 <= kind <= 4:
                out += struct.pack("<HBB", frame, value, kind)
            elif 6 <= kind <= 10:
                out += struct.pack("<HBB", frame, value if value < 24 else 0, kind + 4)
            elif 11 <= kind <= 0x3D:                    # damage and state of a throw, then hand poses
                out += struct.pack("<HBB", frame, value, kind + 13)
                damage += value if kind == 11 else 0
    return out and out + bytes(4), damage


# --- the moves of a guest ---

class Converter:
    """convert() gives, for TTT: `row` (its physical move for each logical move), `moves` {number: (52 bytes, cancels,
    events, sounds)}, `hits` {number: [10 bytes]}, `reactions` {number: 56 bytes} and `scripts` (timed sounds).

    The first word of a move is a number in `animations`, to which the animations are added; in the reactions and
    cancels of a guest, a logical move plus `provisional` is what an opponent suffers and only this guest has."""

    def __init__(self, disc, arcade, slots, curves, guest, voices, animations, first_move, first_hit, first_reaction):
        self.disc, self.arcade, self.slots, self.curves, self.guest = disc, arcade, slots, curves, guest
        self.voices, self.animations = voices, animations
        self.first_move, self.first_hit, self.first_reaction = first_move, first_hit, first_reaction
        self.decoder = guest_anims.Converter(disc)
        self.shared = shared_moves(disc)
        self.own = MoveList(disc.moves_file(guest["moves"]), self.shared)
        self.presets = disc.limb_presets()
        self.moves, self.hits, self.reactions, self.scripts = {}, {}, {}, []
        self.row = list(arcade.rows[guest["base"]])
        self._animation_numbers, self._hit_numbers, self._reaction_numbers, self._script_numbers = {}, {}, {}, {}
        self.commands = {}
        for code in (*range(0xC00E, 0xC04D), *range(0xC7FF, 0xC828)):
            command = arcade.commands.get(disc.command_inputs(code))
            if command:
                self.commands[code] = command
        self.commands.setdefault(0xC040, 3)     # end of a throw of Dr. Bosconovitch, a command TTT does not have: 1 + 2
        self.commands.update({0xC001: 0x8001, 0xC002: 0x8002})

    def convert(self):
        self._place_moves()
        self._find_suffered()
        # logical moves of TTT that launch the opponent: at least 15 frames in the air
        self.launches = {slot for slot, g in enumerate(self.arcade.rows[self.guest["base"]])
                         if self.arcade.moves[g].air_start
                         and self.arcade.moves[g].air_end - self.arcade.moves[g].air_start >= 15}
        numbers = {}                            # index of a move of Tekken 3 -> physical move
        for index in (*range(self.own.count), *self.shared_kept):
            numbers[index] = self._add(*self._move(index))
            self.row[self.places[index]] = numbers[index]
        indices = self.own.slots()
        for slot, place in FIXED.items():
            if indices[slot] in numbers:
                self.row[place] = numbers[indices[slot]]
        self.row[214] = self.row[212]           # one way to lie on the back, one to lie face down
        for slot, place in ((0xA7, 225), (0xA8, 226)):
            if slot in self.slot_to_own:
                self.row[place] = numbers[indices[slot]]
        if self.guest["own_tags"]:
            self._make_tags()
        # selection screen: waits (sitting for the one who cannot stand still), then the pose of the choice
        idle = self.own.move(self.idle)
        waiting = self.slot_to_own.get(0x28, self.idle) if idle.attributes & 4 else self.idle
        for place, index in ((0, waiting), (3, self.slot_to_own.get(self.guest["pose"], self.idle))):
            animation, frames = self._animation(self.own, self.own.move(index).animation)
            cancel = struct.pack(CANCEL, 0x8000, 0, 0, 0, place, 0, 0x3F, frames, frames, 1)
            self.row[place] = self._add(Move(*[0] * 25)._replace(animation=animation, frames=frames), cancel, b"", b"")
        return self

    def _add(self, move, cancels, properties, sounds):
        number = self.first_move + len(self.moves)
        self.moves[number] = struct.pack(MOVE, *move._replace(number=number)), cancels, properties, sounds
        return number

    # --- which logical move of TTT for each move ---

    def _place_moves(self):
        self.slots_of, self.slot_to_own = {}, {}    # index -> logical moves of Tekken 3; the other way for own moves
        for slot, index in enumerate(self.own.slots()):
            if index < NO_MOVE:
                self.slot_to_own[slot] = index
            if index < NO_MOVE or index >= SHARED and slot in SHARED_KEPT:
                self.slots_of.setdefault(index, []).append(slot)
        self.shared_kept = sorted(index for index in self.slots_of if index >= SHARED)
        self.idle, self.places = self.slot_to_own[3], {}
        for index, slots in self.slots_of.items():
            for slot in FIXED:
                if slot in slots:
                    self.places.setdefault(index, FIXED[slot])
        missing = [index for index in (*range(self.own.count), *self.shared_kept) if index not in self.places]
        self.places.update(zip(missing, self._free_places(len(missing))))
        # where a cancel to a logical move of Tekken 3 goes
        self.targets = {**self.slots, **{slot: self.places[index] for index, slots in self.slots_of.items()
                                         for slot in slots}, **FIXED}

    def _free_places(self, count):
        """Logical moves that the base fighter does not have: neither suffered by anyone, nor used by the engine."""
        arcade, row = self.arcade, self.arcade.rows[self.guest["base"]]
        taken = {*ENGINE, *self.slots.values(), *FIXED.values()}
        for r in range(REACTION_COUNT):
            taken.update(arcade.reaction_moves(r))
        taken.update(arcade.read("<H", GENERIC_THROWS + 28 * k)[0] for k in range(8))
        taken.update(arcade.read("<H", THROWS + 28 * k)[0] for k in range(8, 220))
        absent = Counter(row).most_common(1)[0][0]
        # below 620 and from 5100, moves of all the fighters and changes of partner
        free = [slot for slot in range(620, 5100) if slot not in taken and row[slot] == absent]
        assert len(free) >= count, (len(free), count)
        return free[:count]

    # --- what the opponent suffers ---

    def _find_suffered(self):
        """Own moves that are in fact played by the opponent: those of the reactions, then all they lead to."""
        known, found = {*self.slots, *FREE}, set()
        for index in range(self.own.count):
            m = self.own.move(index)
            for reaction in (m.reaction, m.counter_reaction):
                if not reaction:
                    continue
                if reaction >> 12:
                    slots, ends = [self._throw_victim(reaction & 0xFFF)], FREE
                else:
                    slots, ends = self.disc.unpack("<14H", self.disc.at.reactions + 42 * reaction), known
                found.update(slot for slot in slots if slot not in ends and slot in self.slot_to_own)
        waiting = deque(sorted(found))
        while waiting:
            m = self.own.move(self.slot_to_own[waiting.popleft()])
            for command, _, _, _, slot, *_ in self.own.cancels(m.cancels):
                if command != 0xC00C and slot not in found and slot not in known and slot in self.slot_to_own:
                    found.add(slot)
                    waiting.append(slot)
        self.suffered = found
        self.suffered_moves = {self.slot_to_own[slot] for slot in found}

    def _throw_victim(self, throw):
        return self.disc.u16(self.disc.at.throw_victims + 2 * throw)

    def _guest_only(self, slot):
        return self.guest["provisional"] | self.places[self.slot_to_own[slot]]

    def _victim(self, slot, throw):
        """Logical move of TTT that the opponent plays when Tekken 3 says `slot`."""
        if throw and slot in self.slot_to_own and slot not in FREE:
            return self._guest_only(slot)       # even where another fighter's move has the same number
        if slot in self.slots:
            return self.slots[slot]
        if slot == 0x0EB2:
            return 3430
        if slot in self.slot_to_own:
            return self._guest_only(slot)
        for near in (1, -1, 2, -2):
            if slot + near in self.slots:
                return self.slots[slot + near]
        return self.arcade.read("<H", GENERIC_THROWS)[0] if throw else self.slots.get(0xD6E, 1080)

    def _reaction(self, reaction):
        if reaction not in self._reaction_numbers:
            if reaction >> 12:
                fields = [0] * 7 + [self._victim(self._throw_victim(reaction & 0xFFF), True)] * 14
                # the same throw under another kind is the same reaction
                key = 0x1000 | reaction & 0xFFF
            else:
                *slots, angle, high, unknown, crouch, speed, side, ground = self.disc.unpack(
                    "<14H7h", self.disc.at.reactions + 42 * reaction)
                curve = lambda place: 0 if place < 0 else self.curves.get(place, 1)
                fields = [angle & 0xFFFF, curve(high), unknown & 0xFFFF, curve(crouch), speed & 0xFFFF, curve(side),
                          curve(ground), *(self._victim(slot, False) for slot in slots)]
                key = reaction
            if key not in self._reaction_numbers:
                self._reaction_numbers[key] = number = self.first_reaction + len(self.reactions)
                self.reactions[number] = struct.pack("<7I14H", *fields)
            self._reaction_numbers[reaction] = self._reaction_numbers[key]
        return self._reaction_numbers[reaction]

    def _hit(self, damage, reaction, counter_reaction):
        first = self._reaction(reaction)
        entry = struct.pack("<5H", 0xFFFF, damage & 0xFFFF, first,
                            self._reaction(counter_reaction) if counter_reaction else first, 0)
        if entry not in self._hit_numbers:
            self._hit_numbers[entry] = number = self.first_hit + len(self.hits)
            self.hits[number] = [entry]
        return self._hit_numbers[entry]

    # --- animations and sounds ---

    def _animation(self, moves, place):
        """(number of the converted animation, its frames)"""
        data, start = moves.animation(place)
        key = data is self.shared.data, start
        if key not in self._animation_numbers:
            self._animation_numbers[key] = len(self.animations)
            self.animations.append(self.decoder.convert(data, start))
        number = self._animation_numbers[key]
        return number, len(self.animations[number])

    def _sounds(self, moves, index):
        """Up to 3 sounds; voices, blows and special sounds have the same numbers in both games."""
        out = []
        if index != NONE:
            for _, (sound,) in zip(range(3), moves.words("_sounds", "<H", index)):
                if sound == 0xFFFF:
                    break
                if sound >> 12 == 8 and sound & 0xFFF:
                    sound = self._script(sound & 0xFFF)
                    if sound:
                        out.append(sound)
                elif sound >> 12 in (2, 3, 6, 7, 9):
                    out.append(sound)
        return struct.pack(f"<{len(out) + 1}H", *out, 0xFFFF) if out else b""

    def _script(self, number):
        """Number for TTT of a timed series of sounds, or None when nothing of it can be heard."""
        if number not in self._script_numbers:
            events, place = [], self.disc.u32(self.disc.at.sound_scripts + 4 * number)
            while True:
                time, sound = self.disc.unpack("<HH", place)
                time, kind, place = time & 0xFFF, time >> 12, place + 4
                if not time:
                    break
                if kind in (1, 2) and sound >> 12 not in (2, 3, 4, 5) and sound & 0xFFF < 200:
                    key = self.disc.u16(self.disc.at.sound_keys + 2 * (sound & 0xFFF))
                    if key & 0xC000 == 0xC000:          # a sample of the fighter's own voices
                        if not sound >> 12:             # end of the sound: these samples end by themselves
                            continue
                        sound = self.voices.get((key >> 4 & 3, key & 15))
                        if sound is None:
                            continue
                assert time < 256
                events.append((time, kind, sound))
            self._script_numbers[number] = 0x8000 | self.guest["first_script"] + len(self.scripts) if events else None
            if events:
                self.scripts.append(events)
        return self._script_numbers[number]

    # --- cancels ---

    def _open_to(self, test):
        """Can this guest use a cancel with this key test? (1 to 0x17: only this list of moves; from 0x18: all but this
        one; from 0x2F: only against this one, left out; from 0x46: only this character; from 0x5D: all but this one)"""
        moves, character = self.guest["moves"], self.guest["character"]
        if test >= 0x5D:
            return test - 0x5D != character
        if test >= 0x46:
            return test - 0x46 == character
        if test >= 0x2F:
            return False
        if test >= 0x18:
            return test - 0x18 != moves
        return test in (0, moves + 1)

    def _target(self, slot, suffered):
        if suffered:
            if slot == 6:
                return 59                       # the opponent escapes by gathering his strength
            if slot in FIXED:
                return FIXED[slot]
            if slot in self.slots:
                return self.slots[slot]
            if slot in self.suffered:
                return self._guest_only(slot)
        return self.targets.get(slot, IDLE)

    def _cancel(self, cancel, suffered):
        """A cancel for TTT, or None if the guest or the arcade game cannot use it."""
        command, test, condition, value, slot, kind, *frames = cancel
        if command == 0xC000:
            command = 0x8000
        elif not self._open_to(test):
            return None
        else:
            command = command & 0x3FFF if command < 0xC000 else self.commands.get(command)
            if command is None:
                return None
        if condition == 75:
            value = self.arcade.pose_lists[value]
        elif condition == 74:
            value = self.slots.get(value, value)        # move of the opponent
        return command, 0, _condition(condition), value, self._target(slot, suffered), _kind(kind), 0x3F, *frames

    def _group(self, number):
        """A group of cancels shared by the fighters, called by a cancel 0xC00C."""
        place = self.disc.place(self.disc.at.cancel_groups) + 12 * number
        return read_cancels(self.disc.program, place, {0xC00D, 0xC000})[:-1]

    def _move(self, index):
        """(move, cancels, events, sounds) for TTT."""
        slots = set(self.slots_of.get(index, ()))       # the logical moves of Tekken 3 that play this move
        moves, index = self.own.find(index)
        m = moves.move(index)
        animation, frames = self._animation(moves, m.animation)
        properties, throw_damage = _properties(moves, m.properties)
        sounds = self._sounds(moves, m.sounds)
        damage, hit, launcher = m.damage or throw_damage, 0, False
        if m.active_first or damage or m.reaction:
            hit = self._hit(damage, m.reaction, m.counter_reaction)
            first_victim, = struct.unpack_from("<H", self.reactions[self._reaction(m.reaction)], 0x1C)
            launcher = bool(not m.reaction >> 12 and m.active_first and 12 <= damage < 200
                            and first_victim in self.launches)

        own = moves is self.own
        suffered = own and index in self.suffered_moves
        *cancels, last = moves.cancels(m.cancels)
        groups = {c[4] for c in cancels if c[0] == 0xC00C}
        body = [self._cancel(c, suffered) for cancel in cancels
                for c in (self._group(cancel[4]) if cancel[0] == 0xC00C else [cancel])]
        last = self._cancel(last, suffered)

        # changes of partner first, according to the posture
        tags = []
        if suffered:
            pass
        elif own and index == self.idle and m.attributes & 4:
            # Dr. Bosconovitch cannot stand: he falls after 10 frames
            tags = [(*c[:7], 1, 10, 1) for c in self.arcade.standing_tags]
            tags += [(*c[:7], 11, 255, 11) for c in self.arcade.back_tags]
        elif m.attributes & 4 and (own and len(cancels) >= 4 or slots & LYING):
            tags = self.arcade.front_tags if m.attributes & 0x4200 == 0x4200 else self.arcade.back_tags
        elif 0 in groups or slots & STANDING or (own and not hit and not m.active_first and len(cancels) >= 20
                                                 and last[4] in (IDLE, 78)):
            tags = self.arcade.standing_tags
        body = [*tags, *(c for c in body if c)]
        if launcher:
            # change of partner on a launching blow that is not blocked, until 12 frames after it
            start = m.active_first
            body.append((0x4000, TAG_KEY, 26, 0, 5430, 0x22, 0x20,
                         start, min(frames, max(m.active_last, start) + 12), start))

        limbs = moves.limbs(m.limbs, self.presets)
        converted = Move(animation, m.attributes, m.identity, 0, self._target(m.next, False), m.turn, hit, m.push,
                         frames, m.air_start, m.air_end, m.field_1b, 0, 0, _flags(m.flags), *limbs, m.active_first,
                         self._breath_end(m, frames, limbs[0]) if own else m.active_last, m.level, 0, m.profile, 0)
        return converted, b"".join(struct.pack(CANCEL, *c) for c in (*body, last)), properties, sounds

    def _breath_end(self, m, frames, limb):
        """Breaths and clouds of one frame last longer: TTT draws them with a stream of particles."""
        first, last = m.active_first, m.active_last
        more = self.guest["breath"].get(limb, 0) if first and first == last else 0
        if self.guest["name"] == "GON" and limb == 25 and first == 26 and last < 33:
            more = 7                            # his cloud
        return min(max(first, frames - 2), first + more) if more else last

    # --- changes of partner of a guest whose body is not a man's ---

    def _make_tags(self):
        """Copies the moves of the changes of partner of the base fighter with animations of the guest. The path on the
        floor and the turn of the body stay those of TTT, which the engine relies on; the steps follow the ground speed,
        so the feet do not slide."""
        clip = lambda slot: self.decoder.convert(*self.own.animation(self.own.move(self.slot_to_own[slot]).animation))
        # after the first step, two half strides that alternate
        strides = {"run": [clip(0x26), clip(0x27)], "walk": [clip(0x16), clip(0x17)]}
        gaits = {kind: halves[0] + halves[1] for kind, halves in strides.items()}
        speeds = {kind: max(sum(abs(half[-1][2] - half[0][2]) for half in halves) / len(gaits[kind]), 1.0)
                  for kind, halves in strides.items()}
        run, walk = gaits["run"], gaits["walk"]
        still, jump, rise, lie, dive = map(clip, (3, 0x84, 0xA7, 0xA8, 0x181))
        distance = lambda a, b: math.sqrt((b[0] - a[0]) ** 2 + (b[2] - a[2]) ** 2)

        def kind_of(slot, path):
            for kind, chosen in TAG_KINDS.items():
                if slot in chosen:
                    return kind
            speed = distance(path[0], path[-1]) / (len(path) - 1) if len(path) > 1 else 0.0
            if speed < 20:
                return "still"
            return "walk" if speed < (speeds["walk"] + speeds["run"]) / 2 else "run"

        def make(path, kind):
            out, phase, before = [], 0.0, path[0]
            for k, there in enumerate(path):
                if kind in gaits:
                    body = gaits[kind][int(phase) % len(gaits[kind])]
                    phase += min(distance(before, there) / speeds[kind], 2.0)
                elif kind == "rise and run":
                    body = rise[min(2 * k, len(rise) - 1)] if k < 10 else run[(k - 10) % len(run)]
                elif kind == "jump and run":
                    body = jump[k] if k < min(24, len(jump)) else run[(k - 24) % len(run)]
                elif kind == "stop":
                    body = walk[k] if k < 12 else still[(k - 12) % len(still)]
                elif kind == "dive":
                    body = dive[min(k, len(dive) - 1)]
                else:
                    part = lie if kind == "lie" else still
                    body = part[k % len(part)]
                out.append([there[0], body[1], there[2], body[3], body[4] + there[4] & 0xFFFF, *body[5:]])
                before = there
            return out

        arcade, row = self.arcade, self.arcade.rows[self.guest["base"]]
        absent = Counter(row).most_common(1)[0][0]
        animations, numbers = {}, {}
        for slot in TAG_SLOTS:
            g = row[slot]
            if g == absent:
                continue
            address = arcade.animation(g)
            path = guest_anims.decode_ttt(arcade.bank, address)
            kind = kind_of(slot, path)
            if (g, kind) not in numbers:
                if (address, kind) not in animations:
                    animations[address, kind] = len(self.animations)
                    self.animations.append(make(path, kind))
                m = arcade.moves[g]
                numbers[g, kind] = self._add(
                    m._replace(animation=animations[address, kind], cancels=0, sounds=0, properties=0,
                               frames=len(path)),
                    b"".join(struct.pack(CANCEL, *c) for c in arcade.cancels(g)),
                    arcade.list_bytes(PROPERTIES, m.properties, 4, 0),
                    arcade.list_bytes(SOUND_LISTS, m.sounds, 2, 0xFFFF))
            self.row[slot] = numbers[g, kind]


# logical moves of the changes of partner in TTT, and those whose animation is chosen here rather than from their speed
TAG_SLOTS = [*range(5377, 5431), 5465, 5466, *range(5468, 5473), 5481, 5482, *range(5484, 5493)]
TAG_KINDS = {
    "run": (5377, 5378, 5379, 5381, 5411, 5413, 5414, 5490, 5469, 5481),
    "walk": (5410, 5412, 5489),
    "rise and run": range(5415, 5429),
    "jump and run": (5429, 5430),
    "stop": (5466, 5482),
    "dive": (5471, 5472),
    "lie": (5484, 5485, 5486, 5487, 5488, 5491, 5492),
}


# --- voices ---

def _pitch(disc, note, centre, fine):
    """Pitch of the sound chip (0x1000 = 44,100 Hz) for a note of a sample, as the console's library computes it."""
    octave, semitone = divmod(note + 60 - centre, 12)
    assert 0 <= octave <= 5 and fine < 128
    return disc.u16(disc.at.pitches + 2 * (16 * semitone + (fine >> 3))) >> 5 - octave


def _tones(disc, header):
    """{(program, tone): (sample from 1, pitch)} of a voice bank (header "pBAV")."""
    assert header[:4] == b"pBAV"
    programs, _, samples = struct.unpack_from("<3H", header, 18)
    tones = {}
    for program in range(programs):
        for tone in range(16):
            centre, fine, sample = struct.unpack_from("<4xBB16xH", header, 0x820 + 512 * program + 32 * tone)
            if 1 <= sample <= samples:
                tones[program, tone] = sample, _pitch(disc, tone + 0x3C, centre, fine)
    return tones


def _voice_lists(disc, voice):
    """(numbers of cries by kind: attack, hurt, K.O., special; cries: program << 4 | tone; address of the voice)."""
    address = disc.at.voices + 24 * voice
    lists = disc.u32(address)
    counts = disc.unpack("<4h", lists)
    return counts, disc.unpack(f"<{sum(counts)}H", lists + 8), address


def voice_codes(disc, voice):
    """{(program, tone): number of the voice in the moves, 0x2000 to 0x5FFF}."""
    counts, cries, _ = _voice_lists(disc, voice)
    codes, numbers = {}, (kind << 12 | k for kind, count in enumerate(counts, 2) for k in range(count))
    for cry, number in zip(cries, numbers):
        codes.setdefault((cry >> 4 & 3, cry & 15), number)
    return codes


def convert_voices(disc, guest, header, samples, scripts):
    """(directory, samples, number of samples, number of the one that says the name), for sounds.py.

    Directory: per sample { u32 place, u16 size / 8, pitch, 0xFFFF, 1 }; u16 x 6: lengths of the lists of cries, blows
    received and waiting, delay, sound, name; the three lists; u16 numbers of scripts and of events; u16 first event of
    each script; padding to 4 bytes; events { u8 time, u8 kind, u16 sound }, each script ended by a null event."""
    tones, samples = _tones(disc, header), bytearray(samples)
    programs, _, count = struct.unpack_from("<3H", header, 18)
    sizes = [8 * size for size in struct.unpack_from(f"<{count}H", header, 0x820 + 512 * programs + 2)]
    assert sum(sizes) == len(samples)
    pitches = dict.fromkeys(range(1, count + 1), 0x2E3)
    for sample, pitch in tones.values():
        pitches[sample] = max(0x100, min(0x3FFF, pitch))
    directory, place = b"", 0
    for sample, size in enumerate(sizes, 1):
        directory += struct.pack("<I4H", place, size // 8, pitches[sample], 0xFFFF, 1)
        place += size
        if size:
            samples[place - 15] = samples[place - 15] & ~2 | 1          # last block: end of the sound, no loop
    first = guest["first_sound"] - 1
    name = first + tones[0, 0][0]

    counts, cries, address = _voice_lists(disc, guest["voice_t3"])
    _, waiting, hurt, delay, _, _, sound = disc.unpack("<3I4H", address)
    cries = [*counts, *(first + tones[cry >> 4 & 3, cry & 15][0] for cry in cries)]
    light, heavy = disc.unpack("<2h", hurt)
    hurt = [light, heavy, *disc.unpack(f"<{light + heavy}H", hurt + 4)]
    waiting = disc.unpack(f"<{1 + disc.u16(waiting)}H", waiting)
    starts, events = [], []
    for script in scripts:
        starts.append(len(events))
        events += [*script, (0, 0, 0)]
    numbers = [len(cries), len(hurt), len(waiting), delay, sound, name, *cries, *hurt, *waiting,
               len(starts), len(events), *starts]
    directory += struct.pack(f"<{len(numbers)}H", *numbers)
    directory += b"\0" * (-len(directory) % 4) + b"".join(struct.pack("<BBH", *event) for event in events)
    return directory, bytes(samples), count, name
