<script setup lang="ts">
import { getIconUrl } from '../utils/common'

defineProps<{
  icon: number
}>()
</script>

<template>
  <div class="game-icon" :title="`Icon ${icon}`">
    <img loading="lazy" :src="getIconUrl(icon)" alt="" />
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
