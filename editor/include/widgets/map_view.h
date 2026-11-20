/*
 * Copyright (C) 2014-2018 Christopho, Solarus - http://www.solarus-games.org
 *
 * Solarus Quest Editor is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Solarus Quest Editor is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */
#ifndef SOLARUSEDITOR_MAP_VIEW_H
#define SOLARUSEDITOR_MAP_VIEW_H

#include "entities/entity_traits.h"
#include "widgets/editor.h"
#include <QGraphicsView>
#include <QImage>
#include <QPointer>
#include <QVariant>

class QActionGroup;
class QMenu;

namespace SolarusEditor {

class MapModel;
class MapScene;
class ViewSettings;
struct AddableEntity;
using AddableEntities = std::deque<AddableEntity>;

/**
 * @brief Graphical view of the map image, allowing to manage entities.
 */
class MapView : public QGraphicsView {
  Q_OBJECT

public:

  /**
   * @brief Indicates what the user is currently doing on the map view.
   */
  class State {

  public:
    explicit State(MapView& view);
    virtual ~State() = default;

    const MapView& get_view() const;
    MapView& get_view();
    const MapScene& get_scene() const;
    MapScene& get_scene();
    const MapModel& get_map() const;
    MapModel& get_map();
    QPoint to_map_point(const QMouseEvent& mouse_event) const;

    virtual void start();
    virtual void stop();
    virtual void cancel();

    virtual void key_pressed(QKeyEvent& event);
    virtual void key_released(QKeyEvent& event);
    virtual void mouse_pressed(QMouseEvent& event);
    virtual void mouse_released(QMouseEvent& event);
    virtual void mouse_moved(QMouseEvent& event);
    virtual void context_menu_requested(const QPoint& where);
    virtual void tileset_selection_changed(const QString& tileset_id, const QList<int>& indexes);

  private:
    MapView& view;
  };

  explicit MapView(QWidget* parent = nullptr);

  MapModel* get_map();
  MapScene* get_scene();
  void set_map(MapModel* map);
  const ViewSettings* get_view_settings() const;
  void set_view_settings(ViewSettings& view_settings);
  QImage export_to_image();
  const QMap<QString, QAction*>* get_common_actions() const;
  void set_common_actions(const QMap<QString, QAction*>* common_actions);
  Tool get_tool() const;
  void set_tool(Tool tool);

  // Selection.
  bool is_selection_empty() const;
  int get_num_selected_entities() const;
  EntityIndexes get_selected_entities() const;
  void set_selected_entities(const EntityIndexes& indexes);
  void set_selected_entity_and_group(const EntityIndex& index);
  void set_entity_selected(const EntityIndex& index, bool selected);
  void set_entity_and_group_selected(const EntityIndex& index, bool selected);
  void clear_selection();
  EntityModels clone_selected_entities() const;
  void reshape_selected_entities();

  // Information about entities.
  EntityIndex get_entity_index_under_cursor() const;
  bool are_entities_resizable(const EntityIndexes& indexes) const;

  // State of the view.
  void start_state_idle();
  void start_state_drawing_rectangle(const QPoint& initial_point);
  void start_state_moving_entities(const QPoint& initial_point);
  void start_state_resizing_entities();
  void start_state_resizing_speaker_radius(const EntityIndex& index, const QString& field_name,
                                           const QPoint& initial_delta);
  void start_state_adding_entities(EntityModels&& entities, bool use_layer_under_mouse);
  void start_adding_entities_from_tileset(const QString& tileset_id, const QList<int>& indexes);
  void start_state_brush();

  QMenu* create_context_menu();

public slots:

  // Actions.
  void cut();
  void copy();
  void paste();
  void update_zoom();
  void zoom_in();
  void zoom_out();
  void update_grid_visibility();
  void update_layer_visibility(int layer);
  void update_layer_locking(int layer);
  void update_traversables_visibility();
  void update_obstacles_visibility();
  void update_entity_type_visibility(EntityType type);
  void tileset_selection_changed(const QString& tileset_id, const QList<int>& indexes);
  void tileset_id_changed(const QString& tileset_id);
  void notify_tileset_changed();
  void cancel_state_requested();
  void undo_last_command();
  void edit_selected_entity();
  void move_selected_entities(const QPoint& translation, bool allow_merge_to_previous);
  void resize_entities(const QMap<EntityIndex, QRect>& boxes, bool allow_merge_to_previous);
  void set_entity_field(const EntityIndex& index, const QString& key,
                         const QVariant& value, bool allow_merge_to_previous);
  void convert_selected_tiles();
  void change_pattern_of_similar_tiles();
  void select_similar_tiles();
  void flip_selected_tiles_horizontally();
  void flip_selected_tiles_vertically();
  void rotate_selected_tiles_90();
  void rotate_selected_tiles_minus_90();
  void remove_selected_entities();
  void mouse_coordinates_changed(const QPoint& xy);
  void map_selection_changed();

signals:

  void mouse_map_coordinates_changed(const QPoint& xy);
  void mouse_left();
  void stopped_state();

  void undo_requested();
  void change_tool_requested(Tool tool);
  void edit_entity_requested(const EntityIndex& index,
                             EntityModelPtr& values,
                             const QList<QPair<QString, QString>>& user_property_enum_key_renames_to_propagate);
  void move_entities_requested(
      const EntityIndexes& indexes,
      const QPoint& translation,
      bool allow_merge_to_previous);
  void resize_entities_requested(
      const QMap<EntityIndex, QRect>& indexes,
      bool allow_merge_to_previous);
  void set_entity_field_requested(
      const EntityIndex& index,
      const QString& key,
      const QVariant& value,
      bool allow_merge_to_previous);
  void convert_tiles_requested(
      const EntityIndexes& indexes);
  void change_tiles_pattern_requested(
      const EntityIndexes& indexes);
  void flip_tiles_requested(
      const EntityIndexes& indexes, bool flip_x, bool flip_y);
  void rotate_tiles_requested(
      const EntityIndexes& indexes, int delta_degrees);
  void set_entities_direction_requested(
      const EntityIndexes& indexes,
      int direction);
  void set_entities_layer_requested(
      const EntityIndexes& indexes,
      int layer);
  void increase_entities_layer_requested(
      const EntityIndexes& indexes);
  void decrease_entities_layer_requested(
      const EntityIndexes& indexes);
  void bring_entities_to_front_requested(
      const EntityIndexes& indexes);
  void bring_entities_to_back_requested(
      const EntityIndexes& indexes);
  void set_entities_locked_requested(
      const EntityIndexes& indexes, bool locked);
  void set_entities_grouped_requested(
    const EntityIndexes& indexes, bool grouped);
  void add_entities_requested(
      AddableEntities& entities,
      bool replace_selection,
      bool allow_merge_to_previous);
  void remove_entities_requested(const EntityIndexes& indexes);
  void generate_borders_requested(
      const EntityIndexes& indexes);

protected:

  void paintEvent(QPaintEvent* event) override;

  void keyPressEvent(QKeyEvent* event) override;
  void keyReleaseEvent(QKeyEvent* event) override;
  void mousePressEvent(QMouseEvent* event) override;
  void mouseReleaseEvent(QMouseEvent* event) override;
  void mouseMoveEvent(QMouseEvent* event) override;
  void mouseDoubleClickEvent(QMouseEvent* event) override;
  void contextMenuEvent(QContextMenuEvent* event) override;

private:

  void build_context_menu_actions();
  void build_context_menu_layer_actions();
  QMenu* create_direction_context_menu(const EntityIndexes& indexes);
  void set_state(std::unique_ptr<State> state);

  QPointer<MapModel> map;                    /**< The map model. */
  MapScene* scene = nullptr;                 /**< The scene viewed. */
  QPointer<ViewSettings>
      view_settings;                         /**< What is displayed in the view. */
  double zoom = 1.0;                         /**< Zoom factor currently applied. */
  std::unique_ptr<State> state;              /**< Current state of the view. */
  Tool tool = Tool::RECTANGLE;               /**< Current reshape tool used in the view. */

  // Actions of the context menu.
  const QMap<QString, QAction*>*
      common_actions;                        /**< Common actions for the context menu. */
  QAction* edit_action = nullptr;            /**< Action of editing the selected entity. */
  QAction* resize_action = nullptr;          /**< Action of resizing the selected entities. */
  QAction* brush_action = nullptr;           /**< Action of repeating the selected entities with a brush. */
  QAction* convert_tiles_action = nullptr;   /**< Action of converting tiles to/from dynamic ones. */
  QAction* change_pattern_action = nullptr;  /**< Action of changing the pattern of selected tiles. */
  QAction*
      change_pattern_all_action = nullptr;   /**< Action of changing the pattern of all tiles that
                                              * have the same pattern as the selected ones. */
  QAction*
      flip_horizontal_action = nullptr;      /**< Action of flipping selected tiles horizontally. */
  QAction*
      flip_vertical_action = nullptr;        /**< Action of flipping selected tiles vertically. */
  QAction*
      rotate_90_action = nullptr;            /**< Action of rotating selected tiles 90° clockwise. */
  QAction*
      rotate_minus_90_action = nullptr;      /**< Action of rotating selected tiles 90° counter-clockwise. */
  QAction* add_border_action = nullptr;      /**< Action of adding border tiles to the selection. */
  QList<QAction*>
      set_layer_actions;                     /**< Actions of changing the layer of the selected entities. */
  QActionGroup*
      set_layer_actions_group = nullptr;     /**< Groups of exclusive actions to change the layer. */
  QAction* up_one_layer_action = nullptr;    /**< Action of putting selecting entities one layer up. */
  QAction* down_one_layer_action = nullptr;  /**< Action of putting selecting entities one layer down. */
  QAction* bring_to_front_action = nullptr;  /**< Action of bringing selected entities to front. */
  QAction* bring_to_back_action = nullptr;   /**< Action of bringing selected entities to back. */
  QAction* lock_action = nullptr;            /**< Action of locking entities. */
  QAction* unlock_action = nullptr;          /**< Action of unlocking entities. */
  QAction* remove_action = nullptr;          /**< Action of deleting selected entities. */
  QAction* cancel_action = nullptr;          /**< Action of stopping the current state. */

};

}

#endif
