//! The retained layout tree: named rows, columns and cells with their rects.

use std::collections::HashMap;

use crate::control::Control;

/// A rectangle in points, relative to the panel's top left corner.
#[derive(Debug, Clone, Copy, Default, PartialEq)]
pub struct UiRect {
    pub x: f32,
    pub y: f32,
    pub width: f32,
    pub height: f32,
}

#[derive(Debug, Clone, Copy, Default, PartialEq)]
pub struct UiEdges {
    pub left: f32,
    pub right: f32,
    pub top: f32,
    pub bottom: f32,
}

impl UiEdges {
    pub const fn all(value: f32) -> Self {
        Self { left: value, right: value, top: value, bottom: value }
    }

    pub const fn horizontal(value: f32) -> Self {
        Self { left: value, right: value, top: 0.0, bottom: 0.0 }
    }

    fn width(self) -> f32 {
        self.left + self.right
    }

    fn height(self) -> f32 {
        self.top + self.bottom
    }
}

#[derive(Debug, Clone, Copy, PartialEq)]
pub enum UiLength {
    Px(f32),
    Percent(f32),
    /// Containers take the height of their contents. Everything else shares
    /// what is left.
    Auto,
}

impl UiLength {
    fn resolve(self, available: f32) -> Option<f32> {
        match self {
            Self::Px(value) => Some(value.max(0.0)),
            Self::Percent(value) => Some(available * value.clamp(0.0, 100.0) / 100.0),
            Self::Auto => None,
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(crate) enum Kind {
    Leaf,
    Vertical,
    Horizontal,
}

pub(crate) struct Node<M, C> {
    pub kind: Kind,
    pub control: Option<Control<M, C>>,
    pub width: UiLength,
    pub height: UiLength,
    pub gap: f32,
    pub margin: UiEdges,
    pub padding: UiEdges,
    pub children: Vec<String>,
}

pub struct UiLayoutTree<M, C> {
    pub(crate) nodes: HashMap<String, Node<M, C>>,
    rects: HashMap<String, UiRect>,
    root: Option<String>,
    /// Which sections are open and which tabs are chosen. Kept when the tree is
    /// rebuilt.
    pub(crate) open: HashMap<String, bool>,
    pub(crate) tabs: HashMap<String, String>,
    pub(crate) stale: bool,
}

impl<M, C> Default for UiLayoutTree<M, C> {
    fn default() -> Self {
        Self {
            nodes: HashMap::new(),
            rects: HashMap::new(),
            root: None,
            open: HashMap::new(),
            tabs: HashMap::new(),
            stale: true,
        }
    }
}

impl<M, C> UiLayoutTree<M, C> {
    /// Removes all rows before a rebuild.
    pub(crate) fn clear(&mut self) {
        self.nodes.clear();
        self.rects.clear();
        self.root = None;
        self.stale = false;
    }

    /// Panics on a name that is already used, since tests find widgets by name.
    pub(crate) fn insert(&mut self, parent: Option<&str>, name: &str, node: Node<M, C>) {
        assert!(!self.nodes.contains_key(name), "duplicate layout name: {name}");
        self.nodes.insert(name.into(), node);
        match parent {
            Some(parent) => self
                .nodes
                .get_mut(parent)
                .unwrap_or_else(|| panic!("unknown layout parent: {parent}"))
                .children
                .push(name.into()),
            None => self.root = Some(name.into()),
        }
    }

    pub fn set_margin(&mut self, name: &str, margin: UiEdges) {
        if let Some(node) = self.nodes.get_mut(name) {
            node.margin = margin;
        }
    }

    pub fn set_padding(&mut self, name: &str, padding: UiEdges) {
        if let Some(node) = self.nodes.get_mut(name) {
            node.padding = padding;
        }
    }

    pub fn set_size(&mut self, name: &str, width: UiLength, height: UiLength) {
        if let Some(node) = self.nodes.get_mut(name) {
            node.width = width;
            node.height = height;
        }
    }

    pub fn rect(&self, name: &str) -> UiRect {
        self.rects.get(name).copied().unwrap_or_default()
    }

    /// The height the rows ask for.
    pub fn natural_height(&self) -> f32 {
        self.root.as_deref().map_or(0.0, |root| self.height_of(root))
    }

    fn height_of(&self, name: &str) -> f32 {
        let node = &self.nodes[name];
        if let UiLength::Px(height) = node.height {
            return height;
        }
        let heights = node
            .children
            .iter()
            .map(|child| self.height_of(child) + self.nodes[child].margin.height());
        let content = match node.kind {
            Kind::Leaf => 0.0,
            Kind::Horizontal => heights.fold(0.0, f32::max),
            Kind::Vertical => {
                heights.sum::<f32>() + node.gap * node.children.len().saturating_sub(1) as f32
            }
        };
        content + node.padding.height()
    }

    /// Gives every node its rectangle within a panel of this size.
    pub fn calculate(&mut self, width: f32, height: f32) {
        self.rects.clear();
        if let Some(root) = self.root.clone() {
            self.place(&root, UiRect { x: 0.0, y: 0.0, width, height });
        }
    }

    fn place(&mut self, name: &str, rect: UiRect) {
        let node = &self.nodes[name];
        let content = UiRect {
            x: rect.x + node.padding.left,
            y: rect.y + node.padding.top,
            width: (rect.width - node.padding.width()).max(0.0),
            height: (rect.height - node.padding.height()).max(0.0),
        };
        let vertical = node.kind == Kind::Vertical;
        let available = if vertical { content.height } else { content.width };
        // The length of each child along the row or column, where it is set.
        let lengths: Vec<(String, Option<f32>, UiEdges)> = node
            .children
            .iter()
            .map(|child_name| {
                let child = &self.nodes[child_name];
                let length = if vertical {
                    child.height.resolve(content.height).or_else(|| {
                        (child.kind != Kind::Leaf).then(|| self.height_of(child_name))
                    })
                } else {
                    child.width.resolve(content.width)
                };
                (child_name.clone(), length, child.margin)
            })
            .collect();
        let gap = node.gap;
        let used: f32 = lengths
            .iter()
            .filter_map(|(_, length, margin)| {
                length.map(|l| l + if vertical { margin.height() } else { margin.width() })
            })
            .sum::<f32>()
            + gap * lengths.len().saturating_sub(1) as f32;
        let flexible = lengths.iter().filter(|(_, length, _)| length.is_none()).count();
        let share = (available - used).max(0.0) / flexible.max(1) as f32;
        self.rects.insert(name.into(), content);

        let mut cursor = if vertical { content.y } else { content.x };
        for (child_name, length, margin) in lengths {
            let margins = if vertical { margin.height() } else { margin.width() };
            let outer = length.map_or(share, |l| l + margins);
            let inner = (outer - margins).max(0.0);
            let child = &self.nodes[&child_name];
            let child_rect = if vertical {
                UiRect {
                    x: content.x + margin.left,
                    y: cursor + margin.top,
                    width: child
                        .width
                        .resolve(content.width)
                        .unwrap_or((content.width - margin.width()).max(0.0)),
                    height: inner,
                }
            } else {
                UiRect {
                    x: cursor + margin.left,
                    y: content.y + margin.top,
                    width: inner,
                    height: child
                        .height
                        .resolve(content.height)
                        .unwrap_or((content.height - margin.height()).max(0.0)),
                }
            };
            cursor += outer + gap;
            self.place(&child_name, child_rect);
        }
    }
}
