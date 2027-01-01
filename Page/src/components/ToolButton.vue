<script setup lang="ts">
defineProps<{
  icon: string
  label: string
}>()
</script>

<template>
  <button type="button" class="tool" :title="label" :aria-label="label">
    <span class="material-icons-round" aria-hidden="true">{{ icon }}</span>
  </button>
</template>

<style scoped>
.tool {
  display: grid;
  flex: none;
  place-items: center;
  width: 44px;
  height: 44px;
  padding: 0;
  border: 0;
  border-radius: 6px;
  background: var(--ba-pale);
  font-size: 1.5rem;
  cursor: pointer;
}

.tool:hover {
  filter: brightness(1.05);
}

.tool:disabled {
  opacity: 0.45;
  cursor: default;
}
</style>
