<script setup lang="ts">
import { ref, watch } from 'vue'
import { resolveIconUrl } from '../utils/common'

const props = defineProps<{
  icon: number
}>()

const src = ref<string>()

watch(
  () => props.icon,
  async (icon, _oldIcon, onCleanup) => {
    let cancelled = false
    onCleanup(() => {
      cancelled = true
    })
    const url = await resolveIconUrl(icon)
    if (!cancelled) {
      src.value = url
    }
  },
  { immediate: true },
)
</script>

<template>
  <div class="game-icon" :title="`Icon ${icon}`">
    <img v-if="src" :src="src" alt="" loading="lazy" />
  </div>
</template>

<style scoped>
.game-icon {
  display: grid;
  place-items: center;
  flex: none;
  width: 58px;
  height: 58px;
  padding: 5px;
  border: 1px solid var(--ba-line);
  border-radius: 4px;
  background: var(--ba-inset);
}

img {
  width: 100%;
  height: 100%;
  object-fit: contain;
  user-select: none;
}
</style>
