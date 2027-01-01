<script setup lang="ts">
import { onMounted, onUnmounted, useTemplateRef } from 'vue'
import { useI18n } from 'vue-i18n'
import ToolButton from './ToolButton.vue'

defineProps<{
  id: number
  name: string
}>()

const emit = defineEmits<{
  close: []
}>()

defineSlots<{ default(): unknown; footer?(): unknown }>()

const { t } = useI18n()

const dialog = useTemplateRef('dialog')

onMounted(() => {
  dialog.value?.showModal()
  // The page behind the viewer must not scroll along.
  document.documentElement.style.overflow = 'hidden'
})

onUnmounted(() => (document.documentElement.style.overflow = ''))
</script>

<template>
  <dialog ref="dialog" class="viewer" :aria-label="name" @close="emit('close')">
    <header>
      <h2>
        {{ name || t('noName') }}
        <small>ID {{ id }}</small>
      </h2>
      <ToolButton icon="close" :label="t('close')" @click="dialog?.close()" />
    </header>
    <div class="content"><slot /></div>
    <footer v-if="$slots.footer"><slot name="footer" /></footer>
  </dialog>
</template>

<style scoped>
.viewer {
  width: 100vw;
  max-width: none;
  height: 100dvh;
  max-height: none;
  padding: 0;
  border: 0;
  background: var(--ba-page);
  color: var(--ba-ink);
}

.viewer[open] {
  display: grid;
  grid-template: auto minmax(0, 1fr) auto / minmax(0, 1fr);
}

.content {
  min-height: 0;
}

header,
footer {
  display: flex;
  align-items: center;
  justify-content: space-between;
  gap: 10px;
  padding: 6px max(12px, env(safe-area-inset-right)) 6px max(12px, env(safe-area-inset-left));
  background: var(--ba-nav);
}

header {
  padding-top: max(6px, env(safe-area-inset-top));
  border-bottom: 2px solid var(--ba-cyan);
}

footer {
  padding-bottom: max(6px, env(safe-area-inset-bottom));
  border-top: 2px solid var(--ba-cyan);
}

h2 {
  min-width: 0;
  margin: 0;
  font-size: 1.1rem;
  line-height: 1.3;
  overflow-wrap: anywhere;
}

small {
  color: var(--ba-muted);
  font-size: 0.8rem;
  white-space: nowrap;
}
</style>
