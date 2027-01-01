export type Planet = 'earth' | 'namek' | 'saiyan' | 'common' | 'monkey'

/** Translation key of each planet group. */
export const PLANET_LABEL_KEYS: Record<Planet, string> = {
  earth: 'genderEarth',
  namek: 'genderNamekian',
  saiyan: 'genderSaiyan',
  common: 'genderCommon',
  monkey: 'classMonkey',
}

const PLAYABLE: readonly Planet[] = ['earth', 'namek', 'saiyan']

export function getItemPlanet(gender: number): Planet {
  return PLAYABLE[gender] ?? 'common'
}

/**
 * Derive the planet from classId. The NClass `name` is unusable: many servers send
 * placeholder names such as "Ninja Kiếm". A skill listed in several classes is common.
 */
export function getSkillPlanet(classIds: readonly number[]): Planet {
  const [classId] = classIds
  if (classIds.length !== 1 || classId === undefined) {
    return 'common'
  }
  return classId === 4 ? 'monkey' : (PLAYABLE[classId] ?? 'common')
}
