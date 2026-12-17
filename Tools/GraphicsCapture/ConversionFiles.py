"""Keep capture recipes and work files outside the destination Miku project."""
import json


def read_json(path):
    return json.loads(path.read_text(encoding='utf-8-sig'))


def work_directory(path):
    """Export, package and catalog can run without a destination project argument."""
    path = path.resolve()
    for parent in (path, *path.parents):
        if parent.is_dir() and any(parent.glob('*.project')):
            raise ValueError('Write capture work files outside the content project: ' + str(path))
    return path


def offline_path(project, path):
    path = path.resolve()
    if path.is_relative_to(project.resolve().parent):
        raise ValueError('Capture inputs, reports and backups must stay outside the content project: ' + str(path))
    return path


def inside(root, relative):
    path = (root / relative).resolve()
    if not path.is_relative_to(root.resolve()):
        raise ValueError('Expected a path inside ' + str(root) + ': ' + str(relative))
    return path


def content_root(project):
    return (project.parent / read_json(project).get('contentDirectory', 'Content')).resolve()


def read_recipe(project, path):
    path = offline_path(project, path)
    recipe = read_json(path)
    forbidden = {'sceneFile', 'mapFile', 'persistentLevel', 'renderSettings', 'additionalEntities',
                 'additionalActors', 'keyLight', 'lightingRig', 'scalarOverrides'}
    if forbidden.intersection(recipe):
        raise ValueError('Use a mesh or shader conversion profile. Scene settings belong in the .map file.')
    for key in ('sourceSpace', 'transform', 'surfaceRecipe'):
        if key in recipe:
            recipe[key] = read_json(offline_path(project, inside(path.parent, recipe[key])))
    return recipe


def source_basis(project, recipe, matrix_file):
    if matrix_file is not None:
        return read_json(offline_path(project, matrix_file))['basis']
    return (recipe.get('transform') or recipe['sourceSpace'])['basis']
