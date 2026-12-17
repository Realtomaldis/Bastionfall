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
