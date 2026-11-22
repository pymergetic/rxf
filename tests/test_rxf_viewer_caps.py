"""The bits of the gate, of the caps bytes and of the extension bytes, said one by one (what the viewer shows on a hover)."""

from __future__ import annotations

from pymergetic.rxf.viewer import caps
from tests import rxf_model as model


def texts(said: caps.Explanation, *, only_set: bool = True) -> list[str]:
    return [bit.text for bit in said.bits if bit.is_set or not only_set]


def test_the_gate_names_its_caps_bytes_the_lock_and_the_extension() -> None:
    said = caps.gate(0b1100_0111)
    assert [bit.number for bit in said.bits] == list(range(8))
    assert texts(said) == [
        "this byte exists (always 1)",
        "caps byte 1 follows",
        "caps byte 2 follows",
        "LOCK: somebody holds the object",
        "extension bytes follow the caps bytes",
    ]
    assert "no caps byte 3" in texts(said, only_set=False)
    assert said.title == "gate (byte 0) = 11000111"


def test_every_word_bit_of_the_model_is_said_by_the_table_of_its_byte() -> None:
    for name, byte, bit in model.WORD_BITS:
        said = caps.caps(byte, 1 << bit).bits[bit]
        field = name.replace("_", ".", 1)
        if name == "alloc_weight":
            field = "alloc.weight"
        assert said.is_set and said.text.startswith(field), (name, said.text)


def test_the_free_bits_are_free_and_the_others_are_not() -> None:
    free = {
        (2, 6),
        (2, 7),
        (3, 6),
        (4, 6),
        (4, 7),
        (5, 4),
        (5, 5),
        (5, 6),
        (5, 7),
    }
    for number, said in caps.CAPS_BITS.items():
        for bit, text in enumerate(said):
            assert (text == caps.FREE) == ((number, bit) in free), (number, bit)


def test_an_extension_byte_says_its_six_roles_the_anchor_and_the_chain() -> None:
    said = caps.extension(2, 0b1000_0101)
    assert texts(said) == [
        "anchor: this byte exists (always 1)",
        "role 27 (word)",
        "another extension byte follows",
    ]
    assert caps.extension(1, 0b0000_0011).bits[1].text == "role 20 (word)"
    assert caps.extension(4, 0b0100_0001).bits[6].text == "role 43 (word)"


def test_only_the_gate_and_the_caps_bytes_are_explained() -> None:
    assert caps.explain("gate", None, 0x0F) is not None
    assert caps.explain("caps", 3, 0x21) is not None
    assert caps.explain("ext", 1, 0x03) is not None
    assert caps.explain("word", None, 0) is None
    assert caps.explain("caps", 9, 0) is None
