<script setup lang="ts">
defineProps<{
  placeholder: string
}>()

const query = defineModel<string>({ required: true })
</script>

<template>
  <div class="search-bar">
    <span class="material-icons-round" aria-hidden="true">search</span>
    <input
      v-model="query"
      type="search"
      class="ba-input"
      enterkeyhint="search"
      :placeholder="placeholder"
      :aria-label="placeholder"
      @keydown.enter="($event.target as HTMLInputElement).blur()"
    />
  </div>
</template>

<style scoped>
.search-bar {
  position: relative;
}

.material-icons-round {
  position: absolute;
  top: 11px;
  left: 12px;
  color: var(--ba-muted);
  pointer-events: none;
}

.ba-input {
  padding-left: 44px;
}
</style>
