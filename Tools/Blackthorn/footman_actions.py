"""Choose verified V2 takes by action name, independent of import order."""
import re


def actions(names):
    groups = {}
    for name in sorted(names):
        match = re.fullmatch(r'FM_V2_FK_(\d+)_(.+)', name, re.I)
        if not match:
            continue
        label = re.sub('[^a-z]+', ' ', match[2].lower()).strip()
        label = label.removeprefix('sword and shield ')
        if int(match[1]) == 6 and label == 'attack':
            continue
        groups.setdefault(label, []).append(name)

    def pick(label, index=0, fallback=None):
        options = groups.get(label) or groups.get(fallback)
        if not options:
            raise ValueError(f'Missing Footman {label}. Found {sorted(groups)}')
        return options[index % len(options)]

    strikes = groups.get('slash', []) + groups.get('attack', [])
    if not strikes:
        raise ValueError('No eligible attack or slash')
    table = dict(Idle=pick('idle'), Walk=pick('walk'), Run=pick('run'),
                 Cut=strikes[0], Reverse=strikes[1 % len(strikes)],
                 Counter=pick('attack', fallback='slash'),
                 Guard=pick('block'), Parry=pick('block', 1),
                 Rebound=pick('impact', 1), ReboundBack=pick('impact', 2),
                 Stagger=pick('impact'), Kneel=pick('crouch idle', fallback='crouch block idle'),
                 Salute=pick('block idle', fallback='idle'))
    table.update({f'Strike{i}': name for i, name in enumerate(strikes)})
    return table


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
