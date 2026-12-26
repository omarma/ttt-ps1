"""LZ4 blocks (the public "block" format) read by src/port/lz4.c: no header, the reader knows the unpacked size."""

ATTEMPTS = 64               # earlier places tried for each match


def _long_count(out, n):
    while n >= 255:
        out.append(255)
        n -= 255
    out.append(n)


def compress(data):
    """Search through chains of equal 4-byte words, looking one byte ahead."""
    data, size, out = bytes(data), len(data), bytearray()
    head, previous = {}, [-1] * len(data)       # last place of each 4-byte word; the place before, for each place

    def note(at):
        if at + 4 <= size:
            word = data[at:at + 4]
            previous[at] = head.get(word, -1)
            head[word] = at

    def search(at):
        """(length, distance) of the longest match already seen."""
        length, distance, left = 0, 0, ATTEMPTS
        place = head.get(data[at:at + 4], -1) if at + 4 <= size else -1
        while place >= 0 and left and at - place < 65536:
            if at + length < size and data[place + length] == data[at + length]:
                n = 4
                while at + n < size and data[place + n] == data[at + n]:
                    n += 1
                if n > length:
                    length, distance = n, at - place
            place, left = previous[place], left - 1
        return length, distance

    def sequence(literals, length, distance):
        a, b = len(literals), length - 4 if length else 0
        out.append(min(a, 15) << 4 | min(b, 15))
        if a >= 15:
            _long_count(out, a - 15)
        out.extend(literals)
        if length:
            out.extend((distance & 255, distance >> 8))
            if b >= 15:
                _long_count(out, b - 15)

    at = start = 0
    match = None
    while at < size:
        length, distance = match or search(at)
        match = None
        note(at)
        if length >= 4:
            match = search(at + 1)
        if length < 4 or match[0] > length + 1:
            at += 1
            continue
        match = None
        sequence(data[start:at], length, distance)
        for place in range(at + 1, at + length):
            note(place)
        at += length
        start = at
    if start < size or not size:
        sequence(data[start:], 0, 0)
    assert decompress(out, size) == data
    return bytes(out)


def decompress(packed, size):
    """Same algorithm as lz4_unpack() of the game: stops as soon as `size` bytes are written."""
    out, at = bytearray(), 0

    def count(n):
        nonlocal at
        if n == 15:
            while True:
                at += 1
                n += packed[at - 1]
                if packed[at - 1] != 255:
                    break
        return n

    while len(out) < size:
        token = packed[at]
        at += 1
        n = count(token >> 4)
        out += packed[at:at + n]
        at += n
        if len(out) >= size:
            break
        distance = packed[at] | packed[at + 1] << 8
        at += 2
        for _ in range(count(token & 15) + 4):
            out.append(out[-distance])
    assert len(out) == size
    return bytes(out)
