package servlets;

import com.google.gson.Gson;
import jakarta.servlet.annotation.WebServlet;

import database.tables.EditPetKeepersTable;
import jakarta.servlet.annotation.WebServlet;
import jakarta.servlet.ServletException;
import jakarta.servlet.http.HttpServlet;
import jakarta.servlet.http.HttpServletRequest;
import jakarta.servlet.http.HttpServletResponse;
import java.io.IOException;
import java.sql.Connection;
import java.sql.PreparedStatement;
import java.sql.ResultSet;
import java.sql.SQLException;

import database.DB_Connection;

@WebServlet(name = "checkUsername", value = "/checkUsername")
public class checkUsername extends HttpServlet {
    @Override
    protected void doGet(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {

    }

    @Override
    protected void doPost(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {
        StringBuilder sb = new StringBuilder();
        String s;
        while ((s = request.getReader().readLine()) != null) {
            sb.append(s);
        }
        String jsonData=sb.toString();
        Gson gson = new Gson();
        UsernameCheckRequest usernameCheckRequest = gson.fromJson(jsonData, UsernameCheckRequest.class);

        String username = usernameCheckRequest.getUsername();

        boolean exists = isUsernameDuplicate(username);

        response.setStatus(exists? 403 : 200);
        response.setContentType("application/json");
        response.setCharacterEncoding("UTF-8");
        response.getWriter().write("{\"exists\":" + exists + "}");
    }

    public boolean isUsernameDuplicate(String username) {
        try (Connection conn = DB_Connection.getConnection()) {
            String query = "SELECT COUNT(*) FROM (SELECT username FROM petkeepers WHERE username = ? UNION SELECT username FROM petowners WHERE username = ?) as combined";
            try (PreparedStatement pstmt = conn.prepareStatement(query)) {
                pstmt.setString(1, username);
                pstmt.setString(2, username);
                try (ResultSet rs = pstmt.executeQuery()) {
                    if (rs.next()) {
                        return rs.getInt(1) > 0;
                    }
                }
            }
        } catch (SQLException e) {
            e.printStackTrace();
        } catch (ClassNotFoundException e) {
            throw new RuntimeException(e);
        }
        return false;
    }

    class UsernameCheckRequest {
        private String username;

        public String getUsername() {
            return username;
        }
    }
}