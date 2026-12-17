"""Original Blackthorn road company. Run blender -b -P Tools/Blackthorn/friendly.py."""
from pathlib import Path
import sys
from math import sin, cos, tau, radians
import bpy
from mathutils import Vector, Euler, Matrix
sys.path.insert(0,str(Path(__file__).resolve().parent))
from build_rig import build, BONES
from combat_motion import COMBAT, exchange, footing, sample, ease
from harness import Kit, STEEL, RIM, BRASS, EDGE, SOOT

hide, walnut, bone = '703f29','382424','efd5a3'


def tailor(append, weave, gradient, modular=False):
    cloth, dark = ('336458','153632') if archer else ('ae3033','571d2d')
    def tube(bind,c,a,b,r,q=None):
        k=Kit()
        k.stem(a,b,r,r if q is None else q,c,10)
        append(k,bind)
    def pin(bind,c,p,r):
        k=Kit()
        k.stud(*p,r,c)
        append(k,bind)
    def waist(z):
        if z<104: return gradient('pelvis','spine',88,104)(z)
        return gradient('spine','chest',104,123)(z)
    def layer(bind,c,z,x,y,h,dx=0,dy=0):
        weave(c,[(z,x*.94,y*.94,dx),(z+h*.15,x,y,dx),(z+h*.86,x,y,dx),
                 (z+h,x*.94,y*.94,dx)],bind,dy)
    # Padded skirt with double hem, shaped brigandine and diagonal baldric.
    def hem(c,rings):
        # Let the two sides of the hem follow their respective thighs.
        k=Kit()
        k.shell(c, [(z,x,y,0,0) for z,x,y in rings],16,.45)
        weights=[]
        for x,y,z in k.points:
            follow=min(.85,max(0,(90-z)/24))
            right=max(0,min(1,.5+y/16))
            weights.append({'pelvis':1-follow,'thigh_l':follow*(1-right),'thigh_r':follow*right})
        it=iter(weights)
        append(k,lambda z:next(it))
    hem(cloth,[(68,21,26),(71,21,26),(89,16,21)])
    weave(cloth,[(88,16,21,0),(99,13,18,0),
                 (115,16,21,0),(132,15,23,0),(142,10,14,0)],waist,folds=.6)
    for z,c in [(69,dark),(72,bone)]:
        hem(c,[(z,21.7,26.7),(z+1.5,21.7,26.7)])
    weave(hide if archer else RIM,[(97,14,19,0),(102,15,20,0),(116,17,22,0),
          (129,17,23,1),(137,13,22,0),(141,10,14,0)],waist)
    if not archer:
        weave(STEEL,[(110,17,22,1),(113,18,23,1),(129,19,23,1),(136,16,21,0),(141,11,15,0)],waist)
        layer(waist,BRASS,111,18.5,23.4,1.5,1)
    for side in (-1,1):
        for z in range(106,135,6):
            pin(waist,BRASS,(14 if archer else 16,side*13,z),.94)
        if side==1: tube(waist,walnut,(9,-18,100),(19,0,121),2.4)
        tube(waist,walnut,(19,0,121),(8,side*18,138),2.3)
    pin('chest',BRASS,(20,0,121),4.4)
    pin('chest',cloth,(23,0,121),2.2)
    layer('spine',walnut,95,17,22,8)
    layer('spine',BRASS,96,2,5,6,17)
    layer('spine',hide,85,6,6,15,6,21)
    layer('spine',walnut,94,6.6,6.6,4,6,21)
    layer('chest',dark,135,15,21,10)
    layer('chest',cloth,140,16,19,8,2)
    # Head, coif, eyes and brows.
    head='head'
    if archer:
        weave(dark,[(143,14,16,0),(152,16,15,-1),(170,17,15,-1),
              (179,14,13,-2),(185,9,9,-6),(186,3,4,-13)],head,folds=.4)
        weave(cloth,[(168,18,16,1),(173,19,16,0),(181,15,13,-2),
              (187,8,9,-8),(188,2,2,-16)],head)
        layer(head,'bc8056',150,8,10,20,11)
        layer(head,walnut,149,7,10,7,12)
        pin(head,'d49a70',(19,0,159),2.1)
        for s in [-1,1]:
            pin(head,SOOT,(18,s*4.4,162),1.3)
            tube(head,walnut,(19,s*2,164),(17,s*8,166),1.1)
        tube('chest',walnut,(-18,-11,94),(-21,12,146),7,9)
        tube('chest',BRASS,(-21,11,143),(-21,12,146),9.5)
        for i in range(6):
            x=-21+4*cos(i*tau/6)
            y=12+4*sin(i*tau/6)
            tube('chest',bone,(x,y,144),(x,y+10,164+i%3*3),.65)
            tube('chest',cloth,(x,y+7,157),(x,y+10,164+i%3*3),2,.6)
    else:
        layer(head,RIM,145,13,13,30,3)
        weave(STEEL,[(165,21,21,3),(167,22,21,3),(171,15,15,3),(178,13,13,2),
              (184,6,7,2),(185,2,2,2)],head)
        layer(head,BRASS,170,16,16,2,3)
        layer(head,SOOT,160,14,14,5,4)
        layer(head,STEEL,147,14,14,13,4)
        tube(head,BRASS,(19,0,158),(19,0,168),1.6)
        for i in range(-3,4):
            x=18.2-.06*(i*2.4)**2
            tube(head,RIM,(x,i*2.4,151),(x,i*2.4,157),.68)
        weave(cloth,[(183,2,3,2),(191,6,3,-2),(195,8,3,-9),(196,5,2,-17)],head)
    for suffix,s in [('l',-1),('r',1)]:
        y=s*23
        u,f,h=['%s_%s'%(name,suffix) for name in ('upper','lower','hand')]
        def arm(z):
            if z<90: return gradient(h,f,76,85)(z)
            return gradient(f,u,99,111)(z)
        weave(dark,[(74,5,5,0),(93,6,6,0),(105,7,7,0),(123,8,8,0),
                    (134,9,9,0),(140,6,6,0)],arm,y)
        layer(f,hide if archer else STEEL,81,7.3,7.3,20,0,y)
        for z in [82,98]: layer(f,BRASS,z,7.7,7.7,1.6,0,y)
        for j in range(3):
            layer(u,(cloth if archer else STEEL),120+6*j,10+j,10+j,9,0,y)
            layer(u,walnut if archer else RIM,120+6*j,10.5+j,10.5+j,2,0,y)
        layer(h,walnut,69,6,6,14,0,y)
        for j in range(4):
            layer(h,hide,70+2.9*j,3,5,2.6,4,y)
        if s<0 and not archer:
            if modular:
                h = "shield"
            # Heater shield with raised brass chevron.
            for x,c,r in [(6,BRASS,23),(7.5,dark,21),(9,cloth,19)]:
                weave(c,[(43,1,1,x),(57,2,r*.7,x),(73,2,r,x),(98,2,r,x),(102,1,r*.85,x)],h,y)
            for sign in [-1,1]:
                tube(h,bone,(12,y,89),(12,y+sign*17,76),2.5)
            tube(h,bone,(12,y,89),(12,y,55),2.6,.5)
            pin(h,BRASS,(13,y,84),4)
        if s>0 and not archer:
            if modular:
                h = "sword"
            tube(h,walnut,(0,y,62),(0,y,86),2)
            tube(h,BRASS,(0,y-12,85),(0,y+12,85),2)
            pin(h,BRASS,(0,y,62),3)
            weave(EDGE,[(86,1,3.8,0),(94,1,3,0),(149,.7,2,0),(159,.1,.1,0)],h,y)
        if s<0 and archer:
            if modular:
                h = "bow"
            for sign in [-1,1]:
                tube(h,hide,(0,y,76),(-4,y,76+sign*31),2.4,1.8)
                tube(h,hide,(-4,y,76+sign*31),(-17,y,76+sign*55),1.8,.85)
                if not modular:  # The modular bow uses a live string between the hands.
                    tube(lambda z:{'nock' if abs(z-76)<5 else h:1.},bone,
                         (-17,y,76+sign*55),(-17,y,76),.32)
        y=s*10
        t,c,b=['%s_%s'%(name,suffix) for name in ('thigh','calf','foot')]
        weave('342934',[(10,6,6,0),(33,7,7,0),(50,8,8,0),(70,10,9,0),(90,10,10,0)],
              gradient(c,t,43,55),y)
        layer(c,walnut,11,8,8,32,0,y)
        for z in [17,37]: layer(c,hide,z,9,9,4,0,y)
        pin(c,hide if archer else STEEL,(5,y,48),7.1)
        weave(walnut,[(0,14,8,5),(4,15,8,5),(9,13,8,4),(16,8,7,0)],b,y)
        layer(b,SOOT,0,15,8.4,3,5,y)


def animate(rig, role=None):
    archer = role in ('Archer','Wisp')
    hostile = role in ('Warden','Wisp','Waxbound')
    heavy = role == 'Warden'
    spirit = role == 'Wisp'

    scene=bpy.context.scene
    scene.render.fps=30
    rig.animation_data_create()
    bones=rig.pose.bones
    def v(x,y,z): return Vector((x,-y,z))
    def rot(x=0,y=0,z=0): return Euler(tuple(map(radians,(x,y,z)))).to_matrix()
    def along(d): return Vector((0,0,-1)).rotation_difference(d).to_matrix()
    def solve(a,b,hint,length):
        d=(b-a).normalized()
        pole=(hint-d*d.dot(hint)).normalized()
        return (a+b)*.5+pole*max(0,length**2-(a-b).length_squared/4)**.5
    rest = {'Waxbound':(21,35,-18,-32,7,4,0), 'Warden':(24,45,-9,56,14,2,0),
            'Wisp':(31,22,-6,-12,-14,7,.18)}.get(role,(23,30,-24,-44,0,0,0))
    clips = exchange(role,rest)
    for name, duration in [('Idle',60),('Walk',24),('Run',16)]:
        clips[name]=[(0,rest),(duration,rest)]
    if hostile:
        if not spirit:
            del clips['Loose']
        recoil=clips['Stagger'][1][1]
        clips['Fall'] = [(0,rest),(5,recoil),(17,(21,44,-21,19,-5,2,0)),(48,(21,44,-21,19,-5,2,0))]
    else:
        salute=(26,8,20,80,-8,1,.2)
        clips['Salute']=[(0,rest),(10,salute),(23,salute),(35,rest)]
        clips['Kneel']=[(0,rest),(24,rest)]
    for name,keys in clips.items():
        act=bpy.data.actions.new(name)
        rig.animation_data.action=act
        last=keys[-1][0]
        previous={}
        for frame in range(last+1):
            # Rebound tangents must not alter the approach before a parry.
            source={"Rebound":"Cut","ReboundBack":"Reverse","Counter":"Parry"}.get(name,name)
            curve=clips[source] if frame<=10 else keys
            x,y,z,pitch,turn,push,guard=sample(curve,frame)
            combat=name in COMBAT
            advance,rise,weight,shift,sink=footing(role,name,frame,last)
            # Hips lead the shoulders. The grip trails the wrist through the arc.
            hips=sample(curve,min(last,frame+1))[4] if combat and frame else turn
            wrist=sample(curve,max(0,frame-.65))[1] if combat and frame<last else y
            phase=frame/last
            gait={'Walk':1,'Run':1.55}.get(name,0)
            if hostile:
                gait *= .78 if heavy else 1.06 if spirit else .94
            stride=cos(tau*phase)*gait
            breath=sin(tau*phase) if name=='Idle' else 0
            down=name=='Kneel'
            turn+=stride*6
            lean=push+gait*4+down*15
            hip=v(push*.4,2*sin(tau*phase)*gait,85-guard*5-2*gait*cos(2*tau*phase)-down*35)
            if combat:
                hip+=v(weight,shift,-sink)
            chest=hip+v(lean,0,34+breath*1.1-down*6)
            if hostile:
                sway=sin(tau*phase)*gait
                hip.y += sway*(2.3 if heavy else .5)
                chest.y += sway*(4 if heavy else 1)
                turn += stride*(1 if heavy else 5)
            targets={}
            def put(key,pos,r):
                bone=bones[key]
                targets[key]=Matrix.Translation(pos)@r.to_4x4()@bone.bone.matrix_local.to_3x3().to_4x4()
            put('base',v(0,0,0),rot())
            put('pelvis',hip,rot(z=-hips*.34 if combat and frame else turn*.27))
            put('spine',(hip+chest)*.5,rot(y=lean*.75,z=-turn*.4+(turn-hips)*.24 if combat else -turn*.4))
            put('chest',chest,rot(y=lean,z=-turn))
            put('head',chest+v(3,0,42),rot(y=down*29,z=-turn*.23+breath*4))
            for s,suffix in [(-1,'l'),(1,'r')]:
                u=(phase+(.5 if s<0 else 0))%1
                lift=max(0,-sin(tau*u))*gait
                step=(1-4*u if u<=.5 else -cos(tau*(u-.5)))*gait*25
                ankle=v(step-s*(4+guard*11)-down*(33 if s>0 else -18),s*12,10+lift*15)
                if combat:
                    # The rear foot stays planted throughout. Never slide both ankles with the shield.
                    base=4+(1.98 if spirit else 0)
                    ankle=v(-s*base+(advance if s<0 else 0),s*12,10+(rise if s<0 else 0))
                thigh=hip+v(s*stride*3,s*10,0)
                knee=solve(thigh,ankle,v(1,s*.08,0),39.5)
                put('thigh_'+suffix,thigh,along(knee-thigh))
                put('calf_'+suffix,knee,along(ankle-knee))
                put('foot_'+suffix,ankle,rot(y=lift*12+(.9*rise if s<0 else 0),z=-s*5))
                shoulder=chest+rot(z=-turn)@v(0,s*23,13)
                if s>0:
                    hand=chest+v(x-11*stride,y,z+4*gait+breath)
                    grip=rot(y=90-pitch,z=-(wrist-6)*1.55)
                else:
                    hand=chest+v(29+guard*(26 if archer else 12)+7*stride,
                                 -34+guard*(23 if archer else 12),-15+guard*(34 if archer else 26))
                    if role=="Footman" and name in ("Cut","Reverse","Counter","Parry","Rebound","ReboundBack"):
                        hand.y+=advance*.86
                    grip=rot(y=10*stride,z=8)
                if combat:
                    reach=hand-shoulder
                    if reach.length>57:
                        # Ease toward arm extension without snapping the elbow straight.
                        hand=shoulder+reach.normalized()*(57+2.8*(1-1/(1+(reach.length-57)/2.8)))
                elbow=solve(shoulder,hand,v(min(0,hand.z-shoulder.z),s*24,-max(12,hand.x-shoulder.x)),30)
                put('upper_'+suffix,shoulder,along(elbow-shoulder))
                put('lower_'+suffix,elbow,along(hand-elbow))
                put('hand_'+suffix,hand,grip)
            if archer:
                bow=targets['hand_l']@bones['hand_l'].bone.matrix_local.inverted()
                centre=bow@v(-17,-23,76)
                if name=='Loose':
                    pull=ease((frame-1)/2)*ease((7-frame)/2)
                    centre=centre.lerp(targets['hand_r'].translation,pull)
                put('nock',centre,rot())
            if name=='Fall':
                # The actor stays on its lane. Collapse around the ankles and
                # settle the back on the ground before the ash dissolves.
                t=max(0,min(1,(frame-3)/(22 if heavy else 18)))
                angle=-t*t*90+4*sin(t*3.14159)
                impact=max(0,min(1,(frame-(25 if heavy else 21))/6))
                angle+=sin(impact*3.14159)*3
                height=(25 if heavy else 22)*t*t
                topple=Matrix.Translation(v(0,0,height))@rot(y=angle).to_4x4()
                for key in targets:
                    if key!='base':
                        targets[key]=topple@targets[key]
                # Keep heel contact through the impact. Solve the knees again
                # against planted ankles as the pelvis moves towards the ground.
                for side,suffix in [(-1,'l'),(1,'r')]:
                    thigh=targets['thigh_'+suffix].translation
                    foot=targets['foot_'+suffix]
                    ankle=foot.translation
                    ankle.z=10+2*sin(t*3.14159)
                    ankle.x-=t*t*(14+side*3)
                    pole=rot(y=angle)@v(1,side*.08,0)
                    knee=solve(thigh,ankle,pole,39.5)
                    put('thigh_'+suffix,thigh,along(knee-thigh))
                    put('calf_'+suffix,knee,along(ankle-knee))
                    foot.translation=ankle
            for bone in bones:
                key=bone.name
                bind=bone.bone.matrix_local
                parent=bone.parent
                if parent:
                    bind=targets[parent.name]@parent.bone.matrix_local.inverted()@bind
                bone.matrix_basis=bind.inverted()@targets[key]
                if key in previous: bone.rotation_quaternion.make_compatible(previous[key])
                previous[key]=bone.rotation_quaternion.copy()
                for channel in ('location','rotation_quaternion'):
                    bone.keyframe_insert(channel,frame=frame)


if __name__ == '__main__':
    from functools import partial
    for archer in (False,True):
        if archer:
            BONES['nock']=('hand_l',(-17,-23,76))
        role='Archer' if archer else 'Footman'
        build('BH_'+role,tailor,partial(animate,role=role))
