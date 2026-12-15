//! Multi-layer keymap resolution.
//!
//! Original design (not derived from the vendor's unreconstructed ZMK-
//! Studio-compatible keymap/layer persistence format --
//! `docs/HARDWARE-SOFTWARE-MAP.md` explicitly flags that protocol as
//! "never exercised live at all"). This module implements the generic,
//! widely-used momentary-layer-hold / layer-toggle / transparent-binding
//! model common to most mechanical-keyboard firmware, informed by no
//! vendor-specific bytes or behavior.
//!
//! Layer 0 is always the base layer and is always active; it cannot be
//! toggled or held off. Layers `1..L` stack on top of it: resolving a key
//! walks from the highest active layer down to layer 0 and uses the
//! first non-[`Binding::Transparent`] binding found.

use crate::keycode::Keycode;

/// What a single physical key does on a single layer.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Binding {
    /// Emit this HID keyboard-page keycode while held.
    Key(Keycode),
    /// Emit this HID Consumer Page (0x0C) usage ID while held (media
    /// controls: volume, play/pause, track skip, etc. -- see
    /// `crate::consumer::usage`).
    Consumer(u16),
    /// This layer has no opinion for this key; fall through to the next
    /// active layer below (eventually reaching the base layer).
    Transparent,
    /// While held, activate the given layer index. Deactivates again on
    /// release of the same physical key, regardless of what else has
    /// changed layer state in between.
    LayerHold(u8),
    /// On press, flip the given layer index's active/inactive state.
    /// Unlike `LayerHold`, release does nothing.
    LayerToggle(u8),
    /// Explicitly does nothing (distinct from `Transparent`: this binds
    /// the key to "no action" on this layer rather than deferring to a
    /// lower layer).
    NoOp,
}

/// An `N`-key, `L`-layer keymap plus live layer-activation state.
pub struct Keymap<const N: usize, const L: usize> {
    layers: [[Binding; N]; L],
    /// `active[0]` is always true (the base layer); see `set_layer_active`
    /// and `toggle_layer`, which both refuse to touch index 0.
    active: [bool; L],
}

impl<const N: usize, const L: usize> Keymap<N, L> {
    pub fn new(layers: [[Binding; N]; L]) -> Self {
        let mut active = [false; L];
        active[0] = true;
        Self { layers, active }
    }

    /// Read the configured bindings without exposing transient layer state.
    pub fn bindings(&self) -> &[[Binding; N]; L] {
        &self.layers
    }

    /// Replace one binding. Returns `false` when either coordinate is
    /// outside the fixed keymap dimensions; invalid coordinates do not
    /// change the keymap.
    pub fn set_binding(&mut self, layer: usize, key_index: usize, binding: Binding) -> bool {
        let Some(slot) = self
            .layers
            .get_mut(layer)
            .and_then(|keys| keys.get_mut(key_index))
        else {
            return false;
        };
        *slot = binding;
        true
    }

    /// Resolve what key index `i` currently does, by walking active
    /// layers from highest to the base layer (0).
    pub fn resolve(&self, i: usize) -> Binding {
        for layer in (0..L).rev() {
            if self.active[layer] {
                let binding = self.layers[layer][i];
                if binding != Binding::Transparent {
                    return binding;
                }
            }
        }
        Binding::NoOp
    }

    /// Replace every layer's bindings at once (a profile load), leaving
    /// live layer-activation state (`active`) untouched -- switching
    /// which *bindings* are configured is independent of which layers
    /// happen to be held/toggled active at the moment of the switch.
    pub(crate) fn replace_bindings(&mut self, layers: [[Binding; N]; L]) {
        self.layers = layers;
    }

    pub fn is_layer_active(&self, layer: usize) -> bool {
        layer < L && self.active[layer]
    }

    /// Layer 0 (the base layer) is a no-op here by design -- it is always
    /// active and cannot be turned off.
    pub(crate) fn set_layer_active(&mut self, layer: usize, active: bool) {
        if layer != 0 && layer < L {
            self.active[layer] = active;
        }
    }

    pub(crate) fn toggle_layer(&mut self, layer: usize) {
        if layer != 0 && layer < L {
            self.active[layer] = !self.active[layer];
        }
    }
}

impl<const N: usize> Keymap<N, 1> {
    /// Convenience constructor for the common single-layer (no layers at
    /// all) case: wraps a flat `[Keycode; N]` keymap as layer 0. Lives in
    /// its own `impl Keymap<N, 1>` block (rather than the generic
    /// `impl<N, L>` above) so callers never have to specify `L` just to
    /// use it -- the single-layer return type fixes `L = 1` on its own.
    pub fn flat(bindings: [Keycode; N]) -> Self {
        let mut layer0 = [Binding::NoOp; N];
        for i in 0..N {
            layer0[i] = Binding::Key(bindings[i]);
        }
        Keymap::new([layer0])
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn base_layer_is_always_active_and_cannot_be_turned_off() {
        let mut km = Keymap::<2, 2>::new([
            [Binding::Key(Keycode::A), Binding::Key(Keycode::B)],
            [Binding::Transparent, Binding::Key(Keycode::C)],
        ]);
        assert!(km.is_layer_active(0));
        km.set_layer_active(0, false);
        assert!(km.is_layer_active(0), "layer 0 must stay active");
        km.toggle_layer(0);
        assert!(km.is_layer_active(0), "layer 0 must stay active");
    }

    #[test]
    fn transparent_binding_falls_through_to_lower_layer() {
        let mut km = Keymap::<2, 2>::new([
            [Binding::Key(Keycode::A), Binding::Key(Keycode::B)],
            [Binding::Transparent, Binding::Key(Keycode::C)],
        ]);
        // Layer 1 inactive: everything resolves to layer 0.
        assert_eq!(km.resolve(0), Binding::Key(Keycode::A));
        assert_eq!(km.resolve(1), Binding::Key(Keycode::B));

        km.set_layer_active(1, true);
        // Index 0 is Transparent on layer 1 -> falls through to layer 0's A.
        assert_eq!(km.resolve(0), Binding::Key(Keycode::A));
        // Index 1 has its own binding on layer 1 -> C, not B.
        assert_eq!(km.resolve(1), Binding::Key(Keycode::C));
    }

    #[test]
    fn higher_layer_shadows_lower_layer_when_non_transparent() {
        let mut km = Keymap::<1, 3>::new([
            [Binding::Key(Keycode::A)],
            [Binding::Key(Keycode::B)],
            [Binding::Key(Keycode::C)],
        ]);
        assert_eq!(km.resolve(0), Binding::Key(Keycode::A));
        km.set_layer_active(1, true);
        assert_eq!(km.resolve(0), Binding::Key(Keycode::B));
        km.set_layer_active(2, true);
        // Both 1 and 2 active: highest (2) wins.
        assert_eq!(km.resolve(0), Binding::Key(Keycode::C));
        km.set_layer_active(2, false);
        assert_eq!(km.resolve(0), Binding::Key(Keycode::B));
    }

    #[test]
    fn toggle_layer_flips_state_and_ignores_layer_zero() {
        let mut km = Keymap::<1, 2>::new([
            [Binding::Key(Keycode::A)],
            [Binding::Key(Keycode::B)],
        ]);
        assert!(!km.is_layer_active(1));
        km.toggle_layer(1);
        assert!(km.is_layer_active(1));
        km.toggle_layer(1);
        assert!(!km.is_layer_active(1));

        km.toggle_layer(0);
        assert!(km.is_layer_active(0));
    }

    #[test]
    fn out_of_range_layer_index_is_a_no_op_not_a_panic() {
        let mut km = Keymap::<1, 2>::new([
            [Binding::Key(Keycode::A)],
            [Binding::Key(Keycode::B)],
        ]);
        km.set_layer_active(5, true);
        km.toggle_layer(9);
        assert_eq!(km.resolve(0), Binding::Key(Keycode::A));
    }

    #[test]
    fn flat_constructor_wraps_keycodes_as_layer_zero_keys() {
        let km = Keymap::flat([Keycode::A, Keycode::B, Keycode::NONE]);
        assert_eq!(km.resolve(0), Binding::Key(Keycode::A));
        assert_eq!(km.resolve(1), Binding::Key(Keycode::B));
        assert_eq!(km.resolve(2), Binding::Key(Keycode::NONE));
    }
}
