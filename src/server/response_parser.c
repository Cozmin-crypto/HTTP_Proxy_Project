#include "response_parser.h"

#include <stdio.h>
#include <string.h>
#include <strings.h>

int response_parse(Reader *r, const char *req_method, HttpResponse *resp) {
    char line[1024];
    if (reader_read_line(r, line, sizeof line) < 0) return -1;

    char version[16];
    resp->reason[0] = '\0';
    if (sscanf(line, "%15s %d %127[^\n]", version, &resp->status_code, resp->reason) < 2)
        return -1;
    snprintf(resp->version, sizeof resp->version, "%s", version);

    if (http_read_headers(r, resp->headers, &resp->header_count) < 0) return -1;

    /* raspunsuri fara body: la HEAD, 1xx, 204, 304 */
    if (strcasecmp(req_method, "HEAD") == 0 || resp->status_code < 200 ||
        resp->status_code == 204 || resp->status_code == 304)
        return 0;

    const char *te = header_get(resp->headers, resp->header_count, "Transfer-Encoding");
    const char *cl = header_get(resp->headers, resp->header_count, "Content-Length");
    int chunked = (te && strcasestr(te, "chunked"));
    int needs_sync = chunked || !cl;     /* chunked sau citit pana la inchidere */

    if (http_read_body(r, resp->headers, resp->header_count, 1,
                       &resp->body, &resp->body_len) < 0) return -1;

    if (needs_sync) http_sync_body_headers(resp->headers, &resp->header_count, resp->body_len);
    return 0;
}
