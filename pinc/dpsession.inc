<?php

$session_name = SiteConfig::get()->site_abbreviation . "_Session";
$cookie_lifetime = 86400 * 31; // 31 days ~= 1 month

ini_set('session.name', $session_name);
ini_set('session.use_cookies', 1);
ini_set('session.use_only_cookies', 1);
ini_set('session.use_strict_mode', 1);
ini_set('session.cookie_httponly', 1);
ini_set('session.cookie_domain', ''); // A sensible value will be used.
ini_set('session.cookie_lifetime', $cookie_lifetime);
ini_set('session.cookie_secure', SiteConfig::get()->use_secure_cookies);
ini_set('session.cookie_samesite', 'Lax');

global $pguser;
$pguser = null;

// -----------------------------------------------------------------------------

/**
 * Start a session.
 *
 * Record the session variable 'pguser' (from $userID)
 */
function dpsession_begin(string $userID): void
{
    global $pguser;

    _session_set_handlers_and_start();

    $pguser = $userID;
    $_SESSION['pguser'] = $pguser;

    _update_user_activity_time(true);
}

/**
 * Resume a session, if one exists.
 *
 * If the request claimed to belong to a session, and that session is
 * valid/current/non-expired, then refresh the session, and reinstate the
 * global variable ($pguser) of that session.
 */
function dpsession_resume(): void
{
    global $cookie_lifetime, $pguser, $session_name;

    // If there's no cookie they can't be logged in and there's nothing
    // to resume and don't bother sending them a session cookie.
    if (!dpsession_is_cookie_set()) {
        // If this is the first time in this browsing session that they're
        // hitting the site, we grab the request's http_referer (if any),
        // and stash that in a cookie for later use in case they register
        // in this browsing session.
        if (!isset($_COOKIE["http_referer"]) && $referer = $_SERVER["HTTP_REFERER"] ?? '') {
            dp_setcookie('http_referer', $referer);
        }

        return;
    }

    _session_set_handlers_and_start();

    // If it's a valid session, refresh the cookie and update user activity
    if (!empty($_SESSION['pguser'] ?? '')) {
        // Refresh the cookie
        if (($id = session_id()) !== false) {
            dp_setcookie($session_name, $id, time() + $cookie_lifetime);
        }

        // set global variable $pguser
        $pguser = $_SESSION['pguser'];

        _update_user_activity_time(false);
    } else {
        dpsession_end();
    }
}

/**
 * End a session.
 */
function dpsession_end(): void
{
    global $session_name;

    // delete the cookie
    if (dpsession_is_cookie_set()) {
        dp_setcookie($session_name, "", 0);
    }

    session_unset();
    session_destroy();
}

/**
 * Return true if the session cookie has been sent in the request, else false.
 */
function dpsession_is_cookie_set(): bool
{
    global $session_name;
    return isset($_COOKIE[$session_name]);
}

// -----------------------------------------------------------------------------
// User-centric session management functions

/** @return list{string, int}[] */
function load_user_sessions(string $username): array
{
    $sql = sprintf(
        "
        SELECT sid, expiration
        FROM sessions
        WHERE username = '%s'
        ORDER BY expiration
        ",
        DPDatabase::escape($username)
    );
    $result = DPDatabase::query($sql);
    $results = [];
    while ([$sid, $expiration] = mysqli_fetch_row($result)) {
        $results[] = [$sid, $expiration];
    }
    return $results;
}

function delete_user_sessions(string $username): void
{
    $sql = sprintf(
        "
        DELETE FROM sessions
        WHERE username = '%s'
        ",
        DPDatabase::escape($username)
    );
    DPDatabase::query($sql);
}


// -----------------------------------------------------------------------------
// Internal session helper functions

function _update_user_activity_time(bool $update_login_time_too): void
{
    global $pguser;

    $settings = "t_last_activity=UNIX_TIMESTAMP()";

    // To avoid thrashing the users table by updating t_last_activity for
    // every single page load, only update t_last_activity if it hasn't
    // been updated in the last 5 minutes. This should result in reduced
    // DB load while still giving the resolution on a user's activity
    // that we want.
    $additional_where = "AND t_last_activity <= UNIX_TIMESTAMP() - 60 * 5";

    if ($update_login_time_too) {
        $settings = "$settings, last_login=UNIX_TIMESTAMP()";

        // If we're updating the login time, always run the query
        $additional_where = "";
    }

    $sql = sprintf(
        "
        UPDATE users
        SET $settings
        WHERE username='%s' $additional_where
        ",
        DPDatabase::escape($pguser)
    );
    DPDatabase::query($sql);
}

class DPSessionHandler implements SessionHandlerInterface, SessionIdInterface
{
    public function open($session_path, $session_name): bool
    {
        // DB open/close is handled elsewhere, nothing to do here
        return true;
    }

    public function close(): bool
    {
        // DB open/close is handled elsewhere, nothing to do here
        return true;
    }

    #[\ReturnTypeWillChange]
    public function read(string $sid): string|false
    {
        $sql = sprintf(
            "SELECT value FROM sessions WHERE sid = '%s' AND expiration > %d",
            DPDatabase::escape($sid),
            time()
        );
        $result = DPDatabase::query($sql);
        $row = mysqli_fetch_assoc($result);
        if ($row) {
            return $row["value"];
        } else {
            return "";
        }
    }

    public function write(string $sid, string $value): bool
    {
        global $cookie_lifetime;
        $expiration = time() + $cookie_lifetime;

        $query = sprintf(
            "
            INSERT INTO sessions
                (sid, expiration, value, username)
            VALUES
                ('%s', %d, '%s', '%s')
            ON DUPLICATE KEY UPDATE
                expiration = %d,
                value = '%s',
                username = '%s'
            ",
            substr(DPDatabase::escape($sid), 0, 32), // truncate to column size
            $expiration,
            DPDatabase::escape($value),
            DPDatabase::escape($_SESSION["pguser"] ?? ""),
            $expiration,
            DPDatabase::escape($value),
            DPDatabase::escape($_SESSION["pguser"] ?? "")
        );
        $result = DPDatabase::query($query, throw_on_failure: false);
        return $result !== false;
    }

    public function destroy(string $sid): bool
    {
        $result = DPDatabase::query(sprintf(
            "DELETE FROM sessions WHERE sid = '%s'",
            DPDatabase::escape($sid)
        ), throw_on_failure: false);
        return $result !== false;
    }

    #[\ReturnTypeWillChange]
    public function gc(int $lifetime): int|false
    {
        DPDatabase::query(
            sprintf(
                "DELETE FROM sessions WHERE expiration < %d",
                time() - $lifetime
            )
        );

        return DPDatabase::affected_rows();
    }

    public function create_sid(): string
    {
        return session_create_id();
    }

    public function validateId(string $sid): bool
    {
        $sql = sprintf(
            "SELECT COUNT(*) from sessions WHERE sid = '%s'",
            DPDatabase::escape($sid),
        );
        $result = DPDatabase::query($sql);
        if ($row = mysqli_fetch_row($result)) {
            return (int)$row[0] === 1;
        }
        return false;
    }
}

/*
 * Start PHP session management.
 *
 * This will create the session handler and start the session which will
 * create a session in the DB and send the user a session cookie.
 */
function _session_set_handlers_and_start(): void
{
    static $session_handler = null;
    if (! $session_handler) {
        $session_handler = new DPSessionHandler();
        session_set_save_handler($session_handler);
    }

    session_start();
}


// -----------------------------------------------------------------------------
// The 'debouncer' variable

function dpsession_page_set(string $info): void
{
    $_SESSION['debouncer'] = $info;
}

function dpsession_page_is_set(): bool
{
    return isset($_SESSION['debouncer']);
}

function dpsession_page_get(): string
{
    return $_SESSION['debouncer'];
}
