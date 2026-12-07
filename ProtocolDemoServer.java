import java.io.*;
import java.net.*;
import java.nio.charset.StandardCharsets;
import java.time.LocalDateTime;
import java.util.concurrent.*;

public class ProtocolDemoServer {

    private static final int PORT = 8080;

    public static void main(String[] args) throws IOException {
        ServerSocket server = new ServerSocket(PORT);

        System.out.println("HTTP Demo Server started on port " + PORT);
        System.out.println("Open Firefox: http://localhost:8080/");

        ExecutorService pool = Executors.newCachedThreadPool();

        while (true) {
            Socket client = server.accept();
            pool.submit(() -> handleClient(client));
        }
    }

    private static void handleClient(Socket client) {
        try (client;
             BufferedReader in = new BufferedReader(
                 new InputStreamReader(
                     client.getInputStream(),
                     StandardCharsets.ISO_8859_1));
             OutputStream out = client.getOutputStream()) {

            client.setSoTimeout(5000);

            String requestLine = in.readLine();

            if (requestLine == null || requestLine.isBlank()) {
                sendResponse(out, "400 Bad Request",
                    "<h1>400 Bad Request</h1>");
                return;
            }

            System.out.println("\nRequest: " + requestLine);

            String[] parts = requestLine.split(" ");

            if (parts.length != 3) {
                sendResponse(out, "400 Bad Request",
                    "<h1>400 Bad Request</h1>");
                return;
            }

            String method = parts[0];
            String path = parts[1];
            String version = parts[2];

            // Read and display request headers
            String line;
            while ((line = in.readLine()) != null
                    && !line.isEmpty()) {
                System.out.println(line);
            }

            String body;
            String status;

            if (!version.equals("HTTP/1.0")
                    && !version.equals("HTTP/1.1")) {
                status = "505 HTTP Version Not Supported";
                body = "<h1>505 HTTP Version Not Supported</h1>"
                     + "<p>Received: " + escape(version) + "</p>"
                     + "<p>Supported: HTTP/1.0 and HTTP/1.1</p>";

            } else if (!method.equals("GET")
                    && !method.equals("HEAD")) {
                status = "405 Method Not Allowed";
                body = "<h1>405 Method Not Allowed</h1>";

            } else if (path.equals("/")) {
                status = "200 OK";
                body = "<h1>Java HTTP Demo Server</h1>"
                     + "<p>Protocol: " + version + "</p>"
                     + "<p>Server time: " + LocalDateTime.now()
                     + "</p>"
                     + "<ul>"
                     + "<li><a href='/success'>Success</a></li>"
                     + "<li><a href='/created'>Created</a></li>"
                     + "<li><a href='/no-content'>No Content</a></li>"
                     + "<li><a href='/redirect'>Redirect</a></li>"
                     + "<li><a href='/badrequest'>400 Bad Request</a></li>"
                     + "<li><a href='/unauthorized'>401 Unauthorized</a></li>"
                     + "<li><a href='/forbidden'>403 Forbidden</a></li>"
                     + "<li><a href='/notfound'>404 Not Found</a></li>"
                     + "<li><a href='/method'>405 Method Not Allowed</a></li>"
                     + "<li><a href='/large'>413 Content Too Large</a></li>"
                     + "<li><a href='/error'>500 Internal Server Error</a></li>"
                     + "<li><a href='/notimplemented'>501 Not Implemented</a></li>"
                     + "</ul>";

            } else if (path.equals("/success")) {
                status = "200 OK";
                body = "<h1>200 OK</h1><p>Request successful.</p>";

            } else if (path.equals("/created")) {
                status = "201 Created";
                body = "<h1>201 Created</h1><p>Resource created.</p>";

            } else if (path.equals("/no-content")) {
                status = "204 No Content";
                body = "";

            } else if (path.equals("/redirect")) {
                sendRedirect(out);
                return;

            } else if (path.equals("/badrequest")) {
                status = "400 Bad Request";
                body = "<h1>400 Bad Request</h1>";

            } else if (path.equals("/unauthorized")) {
                status = "401 Unauthorized";
                body = "<h1>401 Unauthorized</h1>";

            } else if (path.equals("/forbidden")) {
                status = "403 Forbidden";
                body = "<h1>403 Forbidden</h1>";

            } else if (path.equals("/notfound")) {
                status = "404 Not Found";
                body = "<h1>404 Not Found</h1>";

            } else if (path.equals("/method")) {
                status = "405 Method Not Allowed";
                body = "<h1>405 Method Not Allowed</h1>";

            } else if (path.equals("/large")) {
                status = "413 Content Too Large";
                body = "<h1>413 Content Too Large</h1>";

            } else if (path.equals("/error")) {
                status = "500 Internal Server Error";
                body = "<h1>500 Internal Server Error</h1>";

            } else if (path.equals("/notimplemented")) {
                status = "501 Not Implemented";
                body = "<h1>501 Not Implemented</h1>";

            } else {
                status = "404 Not Found";
                body = "<h1>404 Not Found</h1>"
                     + "<p>Resource does not exist.</p>";
            }

            System.out.println("Response: " + status);

            if (method.equals("HEAD")) {
                sendHeadResponse(out, status, body);
            } else {
                sendResponse(out, status, body);
            }

        } catch (SocketTimeoutException e) {
            System.out.println("Request timed out.");
        } catch (IOException e) {
            System.out.println("Client connection error: "
                               + e.getMessage());
        }
    }

    private static void sendResponse(
            OutputStream out, String status, String body)
            throws IOException {

        byte[] data = body.getBytes(StandardCharsets.UTF_8);

        String headers =
            "HTTP/1.1 " + status + "\r\n"
          + "Content-Type: text/html; charset=UTF-8\r\n"
          + "Content-Length: " + data.length + "\r\n"
          + "Connection: close\r\n"
          + "\r\n";

        out.write(headers.getBytes(StandardCharsets.ISO_8859_1));
        if (!status.startsWith("204 ")) {
            out.write(data);
        }
        out.flush();
    }

    private static void sendHeadResponse(
            OutputStream out, String status, String body)
            throws IOException {

        byte[] data = body.getBytes(StandardCharsets.UTF_8);

        String headers =
            "HTTP/1.1 " + status + "\r\n"
          + "Content-Type: text/html; charset=UTF-8\r\n"
          + "Content-Length: " + data.length + "\r\n"
          + "Connection: close\r\n\r\n";

        out.write(headers.getBytes(StandardCharsets.ISO_8859_1));
        out.flush();
    }

    private static void sendRedirect(OutputStream out)
            throws IOException {
        String response =
            "HTTP/1.1 301 Moved Permanently\r\n"
          + "Location: /success\r\n"
          + "Content-Length: 0\r\n"
          + "Connection: close\r\n\r\n";

        out.write(response.getBytes(StandardCharsets.ISO_8859_1));
        out.flush();
    }

    private static String escape(String value) {
        return value.replace("&", "&amp;")
                    .replace("<", "&lt;")
                    .replace(">", "&gt;");
    }
}
