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

@WebServlet(name = "checkEmail", value = "/checkEmail")
public class checkEmail extends HttpServlet {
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
        EmailCheckRequest emailCheckRequest = gson.fromJson(jsonData, checkEmail.EmailCheckRequest.class);

        String email = emailCheckRequest.getEmail();

        boolean exists = isEmailDuplicate(email);

        response.setStatus(exists? 403 : 200);
        response.setContentType("application/json");
        response.setCharacterEncoding("UTF-8");
        response.getWriter().write("{\"exists\":" + exists + "}");
    }

    public boolean isEmailDuplicate(String email) {
        try (Connection conn = DB_Connection.getConnection()) {
            String query = "SELECT COUNT(*) FROM (SELECT email FROM petkeepers WHERE email = ? UNION SELECT email FROM petowners WHERE email = ?) as combined";
            try (PreparedStatement pstmt = conn.prepareStatement(query)) {
                pstmt.setString(1, email);
                pstmt.setString(2, email);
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

    class EmailCheckRequest {
        private String email;

        public String getEmail() {
            return email;
        }
    }
}