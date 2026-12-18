"""Choose verified V2 takes by action name, independent of import order."""
import re


def _eligible_groups(names):
    """Filter original take suffixes before grouping or assigning gameplay aliases."""
    groups = {}
    for name in sorted(names):
        match = re.fullmatch(r'FM_V2_FK_(\d+)_(.+)', name, re.I)
        if not match:
            continue
        take = re.sub('[^a-z0-9]+', ' ', match[2].lower()).strip().removeprefix('sword and shield ')
        # Mixamo's "slash (2)" becomes slash__2_. The FK index is unrelated.
        if re.fullmatch(r'slash *0*[24]', take):
            continue
        label = re.sub('[^a-z]+', ' ', take).strip()
        if int(match[1]) == 6 and label == 'attack':
            continue
        groups.setdefault(label, []).append(name)
    return groups


def _troop_strikes(groups, role):
    # Keep the numbered pool unique. The editor checks each take for spins
    # before mapping its position to the opening cut, return and counter.
    strikes = groups.get('attack', [])
    if not strikes:
        raise ValueError(f'{role} requires Sword and Shield Attack clips other than 006_attack')
    offset = ('Footman', 'Waxbound', 'Warden').index(role) % len(strikes)
    return strikes[offset:] + strikes[:offset]


def actions(names, *, player=False):
    groups = _eligible_groups(names)

    def pick(label, index=0, fallback=None):
        options = groups.get(label) or groups.get(fallback)
        if not options:
            raise ValueError(f'Missing Footman {label}. Found {sorted(groups)}')
        return options[index % len(options)]

    strikes = (groups.get('slash', []) + groups.get('attack', []) if player
               else _troop_strikes(groups, 'Footman'))
    if not strikes:
        raise ValueError('No eligible attack or slash')
    table = dict(Idle=pick('idle'), Walk=pick('walk'), Run=pick('run'),
                 Cut=strikes[0], Reverse=strikes[1 % len(strikes)],
                 Counter=pick('attack', fallback='slash') if player else strikes[2 % len(strikes)],
                 Guard=pick('block'), Parry=pick('block', 1),
                 Rebound=pick('impact', 1), ReboundBack=pick('impact', 2),
                 Stagger=pick('impact'), Kneel=pick('crouch idle', fallback='crouch block idle'),
                 Salute=pick('block idle', fallback='idle'))
    table.update({f'Strike{i}': name for i, name in enumerate(strikes)})
    return table


def player_actions(names):
    """Keep the tested melee selection, including optional air and held guard takes."""
    clips = sorted(names)
    selected = actions(clips, player=True)
    selected['Hold'] = selected.pop('Salute')
    jumps = [k for k in clips if re.fullmatch(r'FM_V2_FK_\d+_(?:sword_and_shield_)?jump[_0-9]*', k, re.I)]
    if jumps:
        selected['Jump'] = jumps[0]
    return selected


def archer_label(path):
    match = re.search(r'/Clip\d+_(standing_[^/]+)/', path, re.I)
    if not match:
        return None
    return re.sub('_+', '_', match[1].lower()).strip('_')


def archer_actions(names):
    by_label = {}
    for name in sorted(names):
        match = re.fullmatch(r'FM_V2_FK_\d+_(standing_.+)', name, re.I)
        if match:
            by_label[match[1].lower()] = name

    def pick(*options):
        for key in options:
            if 'standing_'+key in by_label:
                return by_label['standing_'+key]
        raise ValueError(f'Missing Archer animation {options}. Found {sorted(by_label)}')

    return dict(Idle=pick('idle_01'), Walk=pick('walk_forward'), Run=pick('run_forward'),
                Aim=pick('aim_overdraw'), Loose=pick('aim_recoil'), Stagger=pick('react_small_from_front'),
                Kneel=pick('block', 'idle_01'), Salute=pick('idle_02_looking', 'idle_01'))


WEAPONS = {'Waxbound': 'Blade', 'Warden': 'Maul', 'Wisp': 'Bow'}


def enemy_actions(role, names):
    """Start each melee role on a different standing attack when available."""
    if role not in WEAPONS:
        raise ValueError(role)
    groups = _eligible_groups(names)

    def pick(key, variant=0):
        if key not in groups:
            raise ValueError(f'{role} missing {key} in FK clips. Found {sorted(groups)}')
        return groups[key][variant % len(groups[key])]

    if role == 'Wisp':
        return dict(Idle=pick('standing idle', 1), Walk=pick('standing aim walk forward'),
                    Run=pick('standing run forward'), Aim=pick('standing aim overdraw'),
                    Loose=pick('standing aim recoil'), Stagger=pick('standing react small from headshot'),
                    Fall=pick('standing death backward'))
    heavy = role == 'Warden'
    strikes = _troop_strikes(groups, role)
    table = dict(Idle=pick('idle', 3 if heavy else 1), Walk=pick('walk', int(heavy)),
                 Run=pick('run', int(heavy)), Cut=strikes[0], Reverse=strikes[1 % len(strikes)],
                 Guard=pick('block', int(not heavy)),
                 Parry=pick('block', int(heavy)),
                 Counter=strikes[2 % len(strikes)], Stagger=pick('impact', 2 if heavy else 1),
                 Rebound=pick('impact', int(heavy)), ReboundBack=pick('impact', int(heavy)+1),
                 Fall=pick('death', int(heavy)))
    table.update({f'Strike{i}': name for i, name in enumerate(strikes)})
    return table
