<script setup lang="ts">
import { computed, ref, shallowRef, useTemplateRef, watch } from 'vue'
import { useI18n } from 'vue-i18n'
import type { MonsterTemplate } from '../types/data'
import { IMAGE_ZOOM, downloadCanvas } from '../utils/gameImages'
import { getMonsterActions, getMovementKind } from '../utils/monsters/actions'
import {
  getFormCount,
  getFramesBox,
  loadMonsterSprite,
  paintFrame,
  type MonsterSprite,
} from '../utils/monsters/sprites'
import LoadingPage from './LoadingPage.vue'
import MonsterAnimation from './MonsterAnimation.vue'
import ToolButton from './ToolButton.vue'
import ViewerDialog from './ViewerDialog.vue'

const props = defineProps<{
  monster: MonsterTemplate
}>()

const emit = defineEmits<{
  close: []
}>()

const { t } = useI18n()

const animation = useTemplateRef('animation')

const sprite = shallowRef<MonsterSprite | null>(null)
const state = ref<'loading' | 'ready' | 'missing' | 'error'>('loading')
const playing = ref(!window.matchMedia('(prefers-reduced-motion: reduce)').matches)
const form = ref(0)
const actionIndex = ref(0)

const formCount = computed(() => getFormCount(props.monster.mobTemplateId))

const actions = computed(() =>
  sprite.value ? getMonsterActions(props.monster, sprite.value, form.value) : [],
)

const allFrames = computed(() => actions.value.flatMap((action) => action.frames))
const frames = computed(() => actions.value[actionIndex.value]?.frames ?? [0])

/** Some attacks reach very far. Only zoom out for those while they are shown. */
const fitFrames = computed(() => [...(actions.value[0]?.frames ?? []), ...frames.value])

/** A monster with a single picture has nothing to play. */
const animated = computed(() => new Set(allFrames.value).size > 1)

async function load() {
  const wantedForm = form.value
  state.value = 'loading'
  try {
    const loaded = await loadMonsterSprite(props.monster.mobTemplateId, wantedForm)
    // Another form may have been picked during the wait.
    if (wantedForm !== form.value) {
      return
    }
    sprite.value = loaded
    actionIndex.value = 0
    state.value = loaded ? 'ready' : 'missing'
  } catch (err) {
    console.error(`Failed to load monster ${props.monster.mobTemplateId}`, err)
    state.value = 'error'
  }
}

watch(form, load, { immediate: true })

async function save() {
  const frame = animation.value?.getCurrentFrame()
  if (!sprite.value || frame === undefined) {
    return
  }
  const { left, top, right, bottom } = getFramesBox(sprite.value, [frame])
  const picture = document.createElement('canvas')
  picture.width = Math.ceil((right - left) * IMAGE_ZOOM)
  picture.height = Math.ceil((bottom - top) * IMAGE_ZOOM)
  const ctx = picture.getContext('2d')
  if (!ctx) {
    return
  }
  paintFrame(ctx, sprite.value, frame, -left * IMAGE_ZOOM, -top * IMAGE_ZOOM, IMAGE_ZOOM)
  try {
    await downloadCanvas(picture, `monster-${props.monster.mobTemplateId}-${frame}.png`)
  } catch (err) {
    console.error(`Failed to save monster ${props.monster.mobTemplateId}`, err)
  }
}
</script>

<template>
  <ViewerDialog :id="monster.mobTemplateId" :name="monster.name" @close="emit('close')">
    <div class="stage">
      <MonsterAnimation
        v-if="state === 'ready' && sprite"
        ref="animation"
        :sprite="sprite"
        :frames="frames"
        :fit-frames="fitFrames"
        :flying="getMovementKind(monster.type) === 'fly'"
        :playing="playing && animated"
        :max-scale="5"
      />
      <LoadingPage v-else-if="state === 'loading'" />
      <div v-else class="ba-panel message" role="alert">
        <p>{{ state === 'missing' ? t('monsterNoData') : t('loadError') }}</p>
        <button v-if="state === 'error'" type="button" class="ba-button" @click="load">
          {{ t('retry') }}
        </button>
      </div>
    </div>

    <template v-if="state !== 'missing'" #footer>
      <div class="choices">
        <fieldset v-if="formCount > 1" class="ba-segment">
          <legend class="visually-hidden">{{ t('form') }}</legend>
          <label v-for="number in formCount" :key="number">
            <input v-model="form" type="radio" name="form" :value="number - 1" />
            {{ t('formNumber', { number }) }}
          </label>
        </fieldset>
        <fieldset v-if="actions.length > 1" class="ba-segment">
          <legend class="visually-hidden">{{ t('action') }}</legend>
          <label v-for="(action, index) in actions" :key="index">
            <input v-model="actionIndex" type="radio" name="action" :value="index" />
            {{ t(action.labelKey) }} {{ action.number }}
          </label>
        </fieldset>
      </div>
      <div class="tools">
        <ToolButton
          v-if="animated"
          :icon="playing ? 'pause' : 'play_arrow'"
          :label="playing ? t('pauseAnimation') : t('playAnimation')"
          @click="playing = !playing"
        />
        <ToolButton
          icon="download"
          :label="t('saveFrame')"
          :disabled="state !== 'ready'"
          @click="save"
        />
      </div>
    </template>
  </ViewerDialog>
</template>

<style scoped>
.stage {
  display: grid;
  place-items: center;
  height: 100%;
  padding: 16px;
  overflow: hidden;
}

.message {
  display: grid;
  justify-items: center;
  gap: 1rem;
  padding: 1.5rem;
}

.message p {
  margin: 0;
}

.choices {
  display: flex;
  flex-wrap: wrap;
  gap: 6px;
  min-width: 0;
}

.choices .ba-segment {
  flex-wrap: wrap;
  min-width: 0;
}

.tools {
  display: flex;
  flex: none;
  gap: 4px;
}
</style>
