// API types for the controller backend (see controller/backend/app/schemas.py).

export type Observation = {
    camera_id: string;
    u: number;
    v: number;
};

export type CameraInfo = {
    camera_id: string;
    serial_number?: string;
    device_name?: string;
    connection_type?: string;
    width: number;
    height: number;
    fps: number;
    connected: boolean;
    stream_url: string;
    snapshot_url: string;
    log_ws_url?: string;
};

export type CameraListResponse = {
    cameras: CameraInfo[];
};

export type VolumetricPointResponse = {
    point_world_xyz: number[];
    point_unity_xyz: number[];
    cameras_used: string[];
    reprojection_error_px: Record<string, number>;
    debug?: Record<string, unknown> | null;
};

export type VolumetricCaptureResponse = {
    capture_file_path: string;
    preview_image_path: string;
    capture_file_url: string;
    preview_image_url: string;
    points_total: number;
    points_per_camera: Record<string, number>;
    cameras_used: string[];
    debug?: Record<string, unknown> | null;
};

export type CalibrationRunStatusResponse = {
    state: string;
    running: boolean;
    started_at_utc?: string | null;
    finished_at_utc?: string | null;
    return_code?: number | null;
    message?: string | null;
    command?: string[] | null;
    log_file?: string | null;
    output_tail?: string | null;
};

export type StartCalibrationResponse = {
    accepted: boolean;
    status: CalibrationRunStatusResponse;
};

export type RecordingStatusResponse = {
    running: boolean;
    can_start: boolean;
    disable_reasons: string[];
    calibration_file: string;
    calibration_file_exists: boolean;
    selected_output_dir?: string | null;
    output_dir_empty?: boolean | null;
    active_output_dir?: string | null;
    start_unix_seconds?: number | null;
    started_at_utc?: string | null;
    stopped_at_utc?: string | null;
    target_fps?: number | null;
    frames_written: number;
    failed_frames: number;
    last_error?: string | null;
    camera_ids: string[];
};

export type PickRecordingOutputDirectoryResponse = {
    selected_output_dir?: string | null;
    cancelled: boolean;
};

export type StartRecordingResponse = {
    accepted: boolean;
    status: RecordingStatusResponse;
};

export type StopRecordingResponse = {
    accepted: boolean;
    status: RecordingStatusResponse;
};