//! Code-first construction of the layout tree.

use crate::{
    control::Control,
    layout::{Kind, Node, UiEdges, UiLayoutTree, UiLength},
};

/// Compact metrics shared by the panels.
pub const ROW_HEIGHT: f32 = 20.0;
pub const ROW_GAP: f32 = 2.0;
const SECTION_HEIGHT: f32 = 22.0;
const DIVIDER_HEIGHT: f32 = 7.0;
const LABEL_WIDTH: f32 = 88.0;

fn node<M, C>(kind: Kind, height: UiLength, gap: f32) -> Node<M, C> {
    Node {
        kind,
        control: None,
        width: UiLength::Auto,
        height,
        gap,
        margin: UiEdges::default(),
        padding: UiEdges::default(),
        children: Vec::new(),
    }
}

/// Adds widgets to one row or column.
pub struct Builder<'a, M, C> {
    tree: &'a mut UiLayoutTree<M, C>,
    parent: String,
}

impl<'a, M: 'static, C: 'static> Builder<'a, M, C> {
    /// Starts a panel: a column that holds all its rows.
    pub fn root(tree: &'a mut UiLayoutTree<M, C>, name: &str) -> Self {
        tree.insert(None, name, node(Kind::Vertical, UiLength::Auto, ROW_GAP));
        Self { tree, parent: name.into() }
    }

    fn child(&mut self, name: &str) -> Builder<'_, M, C> {
        Builder { tree: self.tree, parent: name.into() }
    }

    fn add(&mut self, name: &str, node: Node<M, C>) {
        self.tree.insert(Some(&self.parent), name, node);
    }

    fn in_row(&self) -> bool {
        self.tree.nodes[&self.parent].kind == Kind::Horizontal
    }

    /// One control with its usual height.
    pub fn widget(&mut self, name: &str, control: Control<M, C>) {
        self.sized(name, ROW_HEIGHT, control);
    }

    pub fn sized(&mut self, name: &str, height: f32, control: Control<M, C>) {
        let mut leaf = node(Kind::Leaf, UiLength::Px(height), 0.0);
        leaf.control = Some(control);
        self.add(name, leaf);
    }

    /// A control of a fixed width in a row.
    pub fn fixed(&mut self, name: &str, width: f32, control: Control<M, C>) {
        self.widget(name, control);
        self.tree
            .set_size(name, UiLength::Px(width), UiLength::Px(ROW_HEIGHT));
    }

    /// Takes this part of the row's width, from 0 to 1.
    pub fn share(&mut self, name: &str, part: f32, control: Control<M, C>) {
        self.widget(name, control);
        self.tree
            .set_size(name, UiLength::Percent(part * 100.0), UiLength::Px(ROW_HEIGHT));
    }

    pub fn heading(&mut self, name: &str, text: &str) {
        self.widget(name, Control::heading(text));
    }

    pub fn divider(&mut self, name: &str) {
        self.sized(name, DIVIDER_HEIGHT, Control::divider());
    }

    /// Label column plus an editor in the remaining width.
    pub fn field(&mut self, name: &str, label: &str, control: Control<M, C>) {
        self.row(&format!("{name}_row"), |row| {
            row.fixed(&format!("{name}_label"), LABEL_WIDTH, Control::label(label));
            row.widget(name, control);
        });
    }

    /// Controls beside each other. Those without a fixed width share the rest.
    pub fn row(&mut self, name: &str, contents: impl FnOnce(&mut Builder<'_, M, C>)) {
        assert!(!self.in_row(), "row {name} inside a row");
        self.add(name, node(Kind::Horizontal, UiLength::Px(ROW_HEIGHT), 6.0));
        self.tree.set_margin(name, UiEdges::horizontal(4.0));
        contents(&mut self.child(name));
    }

    /// Controls above each other, also usable as one part of a row.
    pub fn column(&mut self, name: &str, contents: impl FnOnce(&mut Builder<'_, M, C>)) {
        self.add(name, node(Kind::Vertical, UiLength::Auto, ROW_GAP));
        contents(&mut self.child(name));
    }

    /// Collapsible section. The panel remembers whether it is open.
    pub fn section(
        &mut self,
        name: &str,
        title: &str,
        default_open: bool,
        contents: impl FnOnce(&mut Builder<'_, M, C>),
    ) {
        let open = *self.tree.open.entry(name.into()).or_insert(default_open);
        self.sized(name, SECTION_HEIGHT, Control::section(title, open));
        if open {
            self.column(&format!("{name}_body"), contents);
        }
    }

    /// A row of tabs named `<name>.<id>` and the contents of the chosen one.
    pub fn tabs(
        &mut self,
        name: &str,
        tabs: &[(&str, &str)],
        contents: impl FnOnce(&str, &mut Builder<'_, M, C>),
    ) {
        let first = tabs.first().expect("tabs without a tab").0;
        let selected = self
            .tree
            .tabs
            .entry(name.into())
            .or_insert_with(|| first.into())
            .clone();
        self.row(name, |row| {
            for (id, label) in tabs {
                let tab = format!("{name}.{id}");
                row.widget(&tab, Control::tab(name, id, label, *id == selected));
            }
        });
        self.column(&format!("{name}_body"), |body| contents(&selected, body));
    }

    /// Columns of equal width under headers.
    pub fn table(
        &mut self,
        name: &str,
        headers: &[&str],
        rows: impl FnOnce(&mut TableBuilder<'_, '_, M, C>),
    ) {
        self.column(name, |column| {
            column.row(&format!("{name}.header"), |row| {
                for (index, header) in headers.iter().enumerate() {
                    row.widget(&format!("{name}.header.{index}"), Control::muted(*header));
                }
            });
            rows(&mut TableBuilder { column, name: name.into() });
        });
    }
}

pub struct TableBuilder<'b, 'a, M, C> {
    column: &'b mut Builder<'a, M, C>,
    name: String,
}

impl<M: 'static, C: 'static> TableBuilder<'_, '_, M, C> {
    /// `key` names the row and should stay with its record, as `<table>.<key>`.
    pub fn row(&mut self, key: &str, cells: impl FnOnce(&str, &mut Builder<'_, M, C>)) {
        let name = format!("{}.{key}", self.name);
        self.column.row(&name, |row| cells(&name, row));
    }
}
