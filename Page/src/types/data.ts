export interface ServerOption {
  id: string
  name: string
}

export type SortBy = 'id' | 'name' | 'icon'

export type SmallImgEntry = [bigIndex: number, x: number, y: number, width: number, height: number]

/** What a list page needs in order to sort its entries. */
export interface DataEntry {
  id: number
  name: string
  icon?: number
}

export interface MapEntry {
  id: number
  name: string
}

export interface MonsterTemplate {
  mobTemplateId: number
  /** How far it moves away from the place where it appears, in game pixels. */
  rangeMove: number
  speed: number
  type: number
  dartType: number
  hp: number
  name: string
}

export interface ItemTemplate {
  isUpToUp: boolean
  id: number
  type: number
  gender: number
  level: number
  strRequire: number
  icon: number
  part: number
  name: string
  description: string
}

export interface ItemOptionTemplate {
  id: number
  type: number
  name: string
}

export interface Skill {
  point: number
  maxFight: number
  manaUse: number
  skillId: number
  dx: number
  dy: number
  damage: number
  price: number
  coolDown: number
  powRequire: number
  moreInfo: string
}

export interface SkillTemplate {
  id: number
  maxPoint: number
  manaUseType: number
  type: number
  icon: number
  name: string
  description: string
  damInfo: string
  skills: Skill[]
}

export interface NClass {
  classId: number
  name: string
  skillTemplates: SkillTemplate[]
}
