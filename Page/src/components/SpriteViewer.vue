<script setup lang="ts">
import { computed, ref, shallowRef, useTemplateRef, watch } from 'vue'
import { useI18n } from 'vue-i18n'
import { IMAGE_ZOOM, downloadCanvas } from '../utils/gameImages'
import { getFramesBox, paintFrame, type Sprite, type SpriteAction } from '../utils/sprites'
import LoadingPage from './LoadingPage.vue'
import SpriteAnimation from './SpriteAnimation.vue'
import ToolButton from './ToolButton.vue'
import ViewerDialog from './ViewerDialog.vue'

const props = withDefaults(
  defineProps<{
    id: number
    name: string
    /** Load what one form looks like. Resolves to `null` when there is no picture. */
    load: (form: number) => Promise<Sprite | null>
    getActions: (sprite: Sprite, form: number) => SpriteAction[]
    formCount?: number
    flying?: boolean
    missingText: string
    /** Start of the name of a saved picture. */
    fileName: string
  }>(),
  {
    formCount: 1,
    flying: false,
  },
)

const emit = defineEmits<{
  close: []
}>()

const { t } = useI18n()

const animation = useTemplateRef('animation')

const sprite = shallowRef<Sprite | null>(null)
const state = ref<'loading' | 'ready' | 'missing' | 'error'>('loading')
const playing = ref(!window.matchMedia('(prefers-reduced-motion: reduce)').matches)
const form = ref(0)
const actionIndex = ref(0)

const actions = computed(() => (sprite.value ? props.getActions(sprite.value, form.value) : []))

const allFrames = computed(() => actions.value.flatMap((action) => action.frames))
const frames = computed(() => actions.value[actionIndex.value]?.frames ?? [0])

/** Some attacks reach very far. Only zoom out for those while they are shown. */
const fitFrames = computed(() => [...(actions.value[0]?.frames ?? []), ...frames.value])

/** A single picture has nothing to play. */
const animated = computed(() => new Set(allFrames.value).size > 1)

async function loadForm() {
  const wantedForm = form.value
  state.value = 'loading'
  try {
    const loaded = await props.load(wantedForm)
    // Another form may have been picked during the wait.
    if (wantedForm !== form.value) {
      return
    }
    sprite.value = loaded
    actionIndex.value = 0
    state.value = loaded ? 'ready' : 'missing'
  } catch (err) {
    console.error(`Failed to load ${props.fileName} ${props.id}`, err)
    state.value = 'error'
  }
}

watch(form, loadForm, { immediate: true })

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
    await downloadCanvas(picture, `${props.fileName}-${props.id}-${frame}.png`)
  } catch (err) {
    console.error(`Failed to save ${props.fileName} ${props.id}`, err)
  }
}
</script>

<template>
  <ViewerDialog :id="id" :name="name" @close="emit('close')">
    <div class="stage">
      <SpriteAnimation
        v-if="state === 'ready' && sprite"
        ref="animation"
        :sprite="sprite"
        :frames="frames"
        :fit-frames="fitFrames"
        :flying="flying"
        :playing="playing && animated"
        :max-scale="5"
      />
      <LoadingPage v-else-if="state === 'loading'" />
      <div v-else class="ba-panel message" role="alert">
        <p>{{ state === 'missing' ? missingText : t('loadError') }}</p>
        <button v-if="state === 'error'" type="button" class="ba-button" @click="loadForm">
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
            <span>{{ t('formNumber', { number }) }}</span>
          </label>
        </fieldset>
        <fieldset v-if="actions.length > 1" class="ba-segment">
          <legend class="visually-hidden">{{ t('action') }}</legend>
          <label v-for="(action, index) in actions" :key="index">
            <input v-model="actionIndex" type="radio" name="action" :value="index" />
            <span>{{ t(action.labelKey) }} {{ action.number }}</span>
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
