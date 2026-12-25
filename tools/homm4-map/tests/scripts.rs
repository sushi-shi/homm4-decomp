//! What the text form of scripts can say and no map of the game has: words that no script uses, the older versions,
//! and texts and names with odd characters. All that the maps have is checked by `homm4-oracle scripts --check`.

use homm4_map::{Action, Body, BuiltIn, Discrete, ForOwners, Palette, Players, Script, Source};
use homm4_read::Reader;

const RARE_WORDS: &str = r#"begin_combat for none computers
    message "\\\"\r\n\x92"
    gives wood -5 gems 2147483647
{
    dec_damage(this, 5, temporary)
    dec_luck(this_army, 1)
    dec_mana(garrison_any, 65535)
    dec_max_hp(opposing_army_any, 2, lasting)
    dec_max_mana(this_army_most_powerful, 3, temporary)
    dec_pop(dwelling_9, 4)
    clear_l_msg(teal)
    clear_v_msg(current)
    give_spell(opposing_army_least_powerful, bloodlust)
    inc_mana(this, 6)
    inc_move(opposing_army, 255)
    inc_pop(dwelling_1, 7)
    inc_speed(this, 8, lasting)
    give_artifact(this, parchment(none), scroll(acid), none)
    combat(garrison, bandit 5, none, none, orc -1) {} else {
        ask("yes or no?") if ($a) {} else {} else no_op
    }
    if ($"a b" and ($c or $"") and not (not $d or give_skill?(this, tactics, expert))) rem_this
    if (($a and $b) and $c) no_op
    set_num($1, neg(1 - (2 - 3) - 4 * (5 + wom) / 6 % (7 / 8)) + -2147483648)
    if (has_alignment(garrison, might) or has_artifact(garrison, scroll(none))) text("a") with {
        no_op
    }
}"#;

const OLD_VERSIONS: [&str; 2] = [
    r#"begin_combat for red nobody
version 0 {
    text("a")
    win(red)
    lose(owner)
}"#,
    r#"begin_combat for everybody neither
version 1 text("a") with {
    win(opposing)
}"#,
];

/// Turns the text of the first event of an army into bytes, reads the army and gives the text of the event.
fn there_and_back(text: &str) -> String {
    let script = Script { version: 2, action: Action::Nothing };
    let event = Discrete { script, text: b"", materials: [0; 7] };
    let mut room = vec![0; 10 * text.len() + 100];
    let length = Source::BuiltIn(BuiltIn::BeginCombat, event, Players::ALL).compile(text, &mut room).unwrap();
    let first = &room[..length];
    let blank = [&[0, 0, 2, 0, 3, 0][..], b"seq", &[0; 2 + 2 + 28], &[0x7f, 3]].concat();
    // An army of version 6 with nobody in it, its three events, and none of the other sorts.
    let army = [&[1, 6, 0, 0, 0, 0][..], &[0xff; 7], &[0], first, &blank, &blank, &[0; 6]].concat();
    let length = u16::try_from(army.len()).unwrap().to_le_bytes();
    let palette = [&[1, 0, 2, 1, 0, 0, 0, 0, 0, 1, 0, 3, 0, 0, 0, 1, 0][..], &length, &army].concat();
    let palette = Palette::read(&mut Reader::new(&palette)).unwrap();
    let group = palette.pages.iter().next().unwrap().groups.iter().next().unwrap();
    let Body::Army(army) = group.entries.iter().next().unwrap().body else { panic!("an army") };
    let ForOwners { event, owners } = army.events.unwrap().built_in.iter().next().unwrap();
    Source::BuiltIn(BuiltIn::BeginCombat, event, owners).to_string()
}

#[test]
fn what_no_map_has_comes_back_as_the_same_text() {
    for text in [RARE_WORDS].into_iter().chain(OLD_VERSIONS) {
        assert_eq!(there_and_back(text), text);
    }
}
