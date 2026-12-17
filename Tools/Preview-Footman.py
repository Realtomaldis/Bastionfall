"""Select an FM_V2_ animation in the Content Browser, then run in the editor."""
import unreal as ue


def preview():
    clips = [a for a in ue.EditorUtilityLibrary.get_selected_assets()
             if isinstance(a, ue.AnimSequence) and a.get_name().startswith('FM_V2_')]
    if len(clips) != 1:
        raise RuntimeError('Select one FM_V2_ animation in the Content Browser')
    clip = clips[0]
    folder = clip.get_path_name().split('/Clips/')[0]
    meshes = [ue.load_asset(folder+'/Rig/BH_FootmanV2'+s) for s in ('', 'Sword', 'Shield')]
    if any(not m or m.get_editor_property('skeleton') != clip.get_editor_property('skeleton') for m in meshes):
        raise RuntimeError('Expected body and both attachments from the selected V2 run')
    actors = ue.get_editor_subsystem(ue.EditorActorSubsystem)
    view = ue.get_editor_subsystem(ue.UnrealEditorSubsystem)
    eye, rotation = view.get_level_viewport_camera_info()
    point = eye + ue.MathLibrary.get_forward_vector(rotation)*350.0 - ue.Vector(0, 0, 95)
    facing = ue.Rotator(yaw=rotation.yaw+180)
    spawned = []
    try:
        for mesh in meshes:
            actor = actors.spawn_actor_from_class(ue.SkeletalMeshActor, point, facing, transient=True)
            spawned.append(actor)
            actor.set_actor_label('V2 Preview ' + mesh.get_name())
            actor.set_actor_enable_collision(False)
            component = actor.get_editor_property('skeletal_mesh_component')
            component.set_skinned_asset_and_update(mesh)
            if len(spawned) == 1:
                leader = component
                leader.set_animation_mode(ue.AnimationMode.ANIMATION_SINGLE_NODE)
                leader.set_update_animation_in_editor(True)
                leader.play_animation(clip, True)
            else:
                snap = ue.AttachmentRule.SNAP_TO_TARGET
                actor.attach_to_actor(spawned[0], 'None', snap, snap, snap, False)
                component.set_leader_pose_component(leader)
        actors.set_selected_level_actors(spawned)
    except Exception:
        actors.destroy_actors(spawned)
        raise
    ue.log('Footman preview active. Enable viewport Realtime. Delete the three selected actors when done.')


preview()
