"""Choose verified V2 takes by action name, independent of import order."""
import re


def _groups(names):
    groups = {}
    for name in sorted(names):
        match = re.fullmatch(r'FM_V2_FK_(\d+)_(.+)', name, re.I)
        if match:
            label = re.sub('[^a-z]+', ' ', match[2].lower()).strip().removeprefix('sword and shield ')
            groups.setdefault(label, []).append(name)
    return groups


def pinned_attacks(names):
    """Match both FK number and take. Ignore only case and separator spelling."""
    names = list(names)
    sources = {}
    for name in names:
        key = re.sub('[^a-z0-9]+', '', name.lower())
        sources.setdefault(key, []).append(name)
    result = {}
    for action, takes in {
        'Cut': ('039slash',),
        'Reverse': ('035slash2',),
        'StrikeAlternate': ('035slash3', '036slash3'),
        'Counter': ('005attack4',),
    }.items():
        for take in takes:
            matches = sources.get('fmv2fk'+take, [])
            if len(matches) == 1:
                result[action] = matches[0]
                break
            if matches:
                raise ValueError(f'Ambiguous {action} clips: {matches}')
        else:
            found = sorted(n for n in names if re.search('slash|attack', n, re.I))
            raise ValueError(f'Missing FM_V2_FK {takes} for {action}. Available: {found}')
    return result


def actions(names):
    names = list(names)
    groups = _groups(names)

    def pick(label, index=0, fallback=None):
        options = groups.get(label) or groups.get(fallback)
        if not options:
            raise ValueError(f'Missing Footman {label}. Found {sorted(groups)}')
        return options[index % len(options)]

    table = dict(Idle=pick('idle'), Walk=pick('walk'), Run=pick('run'),
                 Guard=pick('block'), Parry=pick('block', 1),
                 Rebound=pick('impact', 1), ReboundBack=pick('impact', 2),
                 Stagger=pick('impact'), Kneel=pick('crouch idle', fallback='crouch block idle'),
                 Salute=pick('block idle', fallback='idle'))
    table.update(pinned_attacks(names))
    return table


def player_actions(names):
    """Keep the tested melee selection, including optional air and held guard takes."""
    clips = sorted(names)
    selected = actions(clips)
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
    """Keep the existing raider actions and pin only the melee strikes."""
    if role not in WEAPONS:
        raise ValueError(role)
    names = list(names)
    groups = _groups(names)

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
    table = dict(Idle=pick('idle', 3 if heavy else 1), Walk=pick('walk', int(heavy)),
                 Run=pick('run', int(heavy)),
                 Guard=pick('block' if heavy else 'crouch block'),
                 Parry=pick('block' if heavy else 'crouch block', 1),
                 Stagger=pick('impact', 2 if heavy else 1),
                 Rebound=pick('impact', int(heavy)), ReboundBack=pick('impact', int(heavy)+1),
                 Fall=pick('death', int(heavy)))
    table.update(pinned_attacks(names))
    return table
