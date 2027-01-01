<script setup lang="ts">
import { onUnmounted, ref } from 'vue'
import { useI18n } from 'vue-i18n'
import { copyToClipboard } from '../utils/common'

const props = defineProps<{
  id: number
}>()

const { t } = useI18n()

const copied = ref(false)
let resetTimer: ReturnType<typeof setTimeout> | undefined

async function copy() {
  copied.value = await copyToClipboard(props.id)
  clearTimeout(resetTimer)
  resetTimer = setTimeout(() => (copied.value = false), 1200)
}

onUnmounted(() => clearTimeout(resetTimer))
</script>

<template>
  <button type="button" class="copy-id" :title="`${t('clickToCopy')} ID`" @click="copy">
    ID {{ id }}
    <span class="material-icons-round" aria-hidden="true">
      {{ copied ? 'check' : 'content_copy' }}
    </span>
    <span class="visually-hidden" aria-live="polite">{{ copied ? t('copied') : '' }}</span>
  </button>
</template>

<style scoped>
.copy-id {
  position: relative;
  display: inline-flex;
  flex: none;
  align-items: center;
  gap: 5px;
  height: 26px;
  padding: 0 8px;
  border: 0;
  border-radius: 4px;
  background: var(--ba-pale);
  font-size: 0.8rem;
  font-weight: 700;
  font-variant-numeric: tabular-nums;
  white-space: nowrap;
  cursor: pointer;
}

/* Larger touch target without a larger button. */
.copy-id::after {
  content: '';
  position: absolute;
  inset: -9px -6px;
}

.copy-id:hover {
  filter: brightness(1.05);
}

.material-icons-round {
  font-size: 0.9rem;
}
</style>
