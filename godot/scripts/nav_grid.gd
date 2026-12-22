class_name NavGrid
extends RefCounted
# Сетка проходимости вместо NavMesh: участки известны заранее.

const CELL := 0.25
const RADIUS := 0.36
const ORIGIN := Vector2(-5.5, -26.75)
const SIZE := Vector2i(70, 110)

var _grid := AStarGrid2D.new()


func _init(walkable: Array[Rect2], solids: Array[Rect2]) -> void:
	_grid.region = Rect2i(Vector2i.ZERO, SIZE)
	_grid.cell_size = Vector2(CELL, CELL)
	_grid.diagonal_mode = AStarGrid2D.DIAGONAL_MODE_ONLY_IF_NO_OBSTACLES
	_grid.update()
	for y in SIZE.y:
		for x in SIZE.x:
			var cell := Vector2i(x, y)
			_grid.set_point_solid(cell, not _fits(_center(cell), walkable, solids))


func is_free(at: Vector3) -> bool:
	var cell := _cell(at)
	return _grid.is_in_boundsv(cell) and not _grid.is_point_solid(cell)


# Пустой путь — дороги нет.
func find_path(from: Vector3, to: Vector3) -> PackedVector3Array:
	var start := _nearest_free(_cell(from))
	var finish := _nearest_free(_cell(to))
	var result := PackedVector3Array()
	if start.x < 0 or finish.x < 0:
		return result
	var cells := _grid.get_id_path(start, finish)
	if cells.is_empty():
		return result
	var points: Array[Vector3] = [from]
	for cell in cells:
		var p := _center(cell)
		points.append(Vector3(p.x, 0, p.y))
	if is_free(to):
		points.append(Vector3(to.x, 0, to.z))
	# Срезаем лишние повороты
	var i := 0
	while i < points.size() - 1:
		var j := points.size() - 1
		while j > i + 1 and not is_line_free(points[i], points[j]):
			j -= 1
		result.append(points[j])
		i = j
	return result


func is_line_free(from: Vector3, to: Vector3) -> bool:
	var steps := ceili(Vector2(from.x - to.x, from.z - to.z).length() / (CELL * 0.4))
	for i in range(1, steps + 1):
		if not is_free(from.lerp(to, float(i) / steps)):
			return false
	return true


static func _fits(at: Vector2, walkable: Array[Rect2], solids: Array[Rect2]) -> bool:
	for i in 9:
		var p := at if i == 8 else at + Vector2.from_angle(TAU * i / 8.0) * RADIUS
		if not walkable.any(func(rect: Rect2) -> bool: return rect.grow(0.001).has_point(p)):
			return false
	for solid in solids:
		if at.distance_to(at.clamp(solid.position, solid.end)) < RADIUS:
			return false
	return true


func _nearest_free(cell: Vector2i) -> Vector2i:
	var best := Vector2i(-1, -1)
	var best_distance := INF
	for y in range(-6, 7):
		for x in range(-6, 7):
			var other := cell + Vector2i(x, y)
			var distance := Vector2(x, y).length()
			if distance < best_distance and _grid.is_in_boundsv(other) and not _grid.is_point_solid(other):
				best = other
				best_distance = distance
	return best


static func _cell(at: Vector3) -> Vector2i:
	return Vector2i(((Vector2(at.x, at.z) - ORIGIN) / CELL).floor())


static func _center(cell: Vector2i) -> Vector2:
	return ORIGIN + (Vector2(cell) + Vector2(0.5, 0.5)) * CELL
